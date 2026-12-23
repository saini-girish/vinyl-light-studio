#!/usr/bin/env python3
"""Vinyl Light Studio: one-time Spotify PKCE + USB provisioning utility.

Uses Python's standard library, binds the callback only to 127.0.0.1, and
never writes OAuth credentials to disk or prints access/refresh tokens.
Transfers the Spotify Client ID and refresh token over a physically connected USB serial port to v1.0a firmware.
"""

import base64
import hashlib
import glob
import time
import json
import secrets
import sys
import urllib.error
import urllib.parse
import urllib.request
import webbrowser
from http.server import BaseHTTPRequestHandler, HTTPServer

REDIRECT_URI = "http://127.0.0.1:8765/callback"
SCOPES = "user-read-currently-playing user-read-playback-state"


def api_json(url, *, params=None, bearer=None):
    headers = {"Accept": "application/json"}
    data = None
    if params is not None:
        headers["Content-Type"] = "application/x-www-form-urlencoded"
        data = urllib.parse.urlencode(params).encode("ascii")
    if bearer:
        headers["Authorization"] = "Bearer " + bearer
    req = urllib.request.Request(url, data=data, headers=headers)
    try:
        with urllib.request.urlopen(req, timeout=20) as response:
            if response.status == 204:
                return None
            return json.load(response)
    except urllib.error.HTTPError as exc:
        try:
            details = json.load(exc)
            err = details.get("error", {})
            if isinstance(err, dict):
                reason = err.get("message", str(err.get("status", "Unknown error")))
            else:
                reason = str(err)
        except (ValueError, OSError):
            reason = "No error details"
        raise RuntimeError(f"Spotify responded with HTTP {exc.code}: {reason}") from None


def main():
    print("Vinyl Light Studio — Spotify pairing and USB provisioning")
    print("No Client Secret is needed. OAuth tokens are not saved or displayed.\n")
    client_id = input("Paste your Spotify Client ID (not Client Secret): ").strip()
    if not client_id or any(c.isspace() for c in client_id):
        sys.exit("Invalid Client ID. Obtain it from your Spotify app's Settings page.")

    verifier = secrets.token_urlsafe(64)
    challenge = base64.urlsafe_b64encode(hashlib.sha256(verifier.encode("ascii")).digest()).decode("ascii").rstrip("=")
    state = secrets.token_urlsafe(24)
    result = {}

    class CallbackHandler(BaseHTTPRequestHandler):
        def do_GET(self):
            path = urllib.parse.urlsplit(self.path)
            if path.path != "/callback":
                self.send_error(404)
                return
            query = urllib.parse.parse_qs(path.query)
            if query.get("state", [None])[0] != state:
                result["error"] = "OAuth state mismatch; authorization rejected."
            elif "error" in query:
                result["error"] = "Spotify authorization denied: " + query["error"][0]
            else:
                result["code"] = query.get("code", [None])[0]
            ok = bool(result.get("code"))
            message = ("Spotify authorized. You may return to Terminal."
                       if ok else "Authorization failed. Return to Terminal.")
            body = ("<!doctype html><html><meta charset='utf-8'><title>Vinyl Light Studio</title>"
                    "<body style='font:18px system-ui;padding:45px'>" + message + "</body></html>").encode("utf-8")
            self.send_response(200 if ok else 400)
            self.send_header("Content-Type", "text/html; charset=utf-8")
            self.send_header("Content-Length", str(len(body)))
            self.send_header("Cache-Control", "no-store")
            self.end_headers()
            self.wfile.write(body)

        def log_message(self, *_args):
            pass  # Never print the URL containing the authorization code.

    try:
        httpd = HTTPServer(("127.0.0.1", 8765), CallbackHandler)
    except OSError as exc:
        sys.exit(f"Cannot start local callback server on port 8765: {exc}")

    params = urllib.parse.urlencode({
        "client_id": client_id,
        "response_type": "code",
        "redirect_uri": REDIRECT_URI,
        "scope": SCOPES,
        "state": state,
        "code_challenge_method": "S256",
        "code_challenge": challenge,
    })
    url = "https://accounts.spotify.com/authorize?" + params
    httpd.timeout = 180
    print("\nOpening Spotify authorization in your browser...")
    print("If the browser does not open, check your default browser and try again.")
    print("You have 3 minutes to approve the read-only permissions.")
    webbrowser.open(url)
    try:
        httpd.handle_request()
    finally:
        httpd.server_close()

    if not result.get("code"):
        sys.exit(result.get("error", "No Spotify callback received within 3 minutes."))
    try:
        token_response = api_json("https://accounts.spotify.com/api/token", params={
            "client_id": client_id,
            "grant_type": "authorization_code",
            "code": result["code"],
            "redirect_uri": REDIRECT_URI,
            "code_verifier": verifier,
        })
        access_token = token_response["access_token"]
        refresh_token = token_response.get("refresh_token", "")
        if not refresh_token:
            sys.exit("Spotify did not return a refresh token. Reauthorize and retry.")
    except (RuntimeError, KeyError) as exc:
        sys.exit("Token exchange failed: " + str(exc))

    # Prove the new refresh token is usable before sending it to the board.
    # Spotify may rotate the token; provision the replacement when present.
    try:
        refreshed = api_json("https://accounts.spotify.com/api/token", params={
            "grant_type": "refresh_token", "refresh_token": refresh_token,
            "client_id": client_id,
        })
        if not refreshed.get("access_token"):
            sys.exit("Refresh test returned no access token; ESP32 was not paired.")
        refresh_token = refreshed.get("refresh_token") or refresh_token
        access_token = refreshed["access_token"]
        print("Fresh-token refresh test PASSED on Mac.")
    except RuntimeError as exc:
        sys.exit("Fresh-token refresh test FAILED before USB transfer: " + str(exc))

    body = urllib.parse.urlencode({
        "grant_type": "refresh_token", "refresh_token": refresh_token,
        "client_id": client_id,
    }).encode("ascii")
    print("Token fingerprint (safe to share):", hashlib.sha256(refresh_token.encode("ascii")).hexdigest()[:16])
    print("Request body fingerprint (safe to share):", hashlib.sha256(body).hexdigest()[:16])

    print("\nSuccess: Spotify authorization completed using PKCE.")
    print("Checking the song currently playing on your Spotify account...")
    for attempt in range(3):
        try:
            playback = api_json(
                "https://api.spotify.com/v1/me/player/currently-playing",
                bearer=access_token,
            )
        except RuntimeError as exc:
            print("Playback request failed:", exc)
            break
        if playback and playback.get("item"):
            track = playback["item"]
            artists = ", ".join(a.get("name", "") for a in track.get("artists", [])) or "Unknown"
            album = track.get("album") or {}
            print("\nCurrent Spotify information:")
            print("  Song:   ", track.get("name", "Unknown"))
            print("  Artist: ", artists)
            print("  Album:  ", album.get("name", "Unknown"))
            print("  Playing:", bool(playback.get("is_playing")))
            print("  Artwork URL available:", bool(album.get("images")))
            print("\nConnection test PASSED. No credentials have been saved.")
            break
        print("No active Spotify track reported (HTTP 204 or empty track).")
        if attempt < 2:
            input("Play a song in Spotify on your phone, then press Enter to retry...")
    else:
        print("Authorization works, but Spotify did not report an active track.")
    print("\nNext: pair with ESP32-S3 by USB cable (do NOT open Arduino Serial Monitor concurrently).")
    try:
        import serial
    except ImportError:
        sys.exit("Missing pyserial. Run: python3 -m pip install --user pyserial; then rerun this utility.")
    ports = sorted(set(glob.glob('/dev/cu.usbmodem*') + glob.glob('/dev/cu.usbserial*') + glob.glob('/dev/cu.SLAB_USBtoUART*')))
    if ports:
        print("Available USB serial ports:")
        for p in ports:
            print("  ",p)
    port = input("Enter your ESP32 USB serial port (example /dev/cu.usbmodem101): ").strip()
    if not port.startswith('/dev/cu.') or len(port)>120:
        sys.exit("Choose a Mac USB serial port under /dev/cu.*")
    print("Provisioning Spotify refresh token into ESP32 NVS over USB. No token is printed or saved on Mac.")
    try:
        with serial.Serial(port, baudrate=115200, timeout=1, write_timeout=5) as connection:
            time.sleep(4)  # Opening serial can reset some ESP32 variants.
            connection.reset_input_buffer()
            command='SPOTIFY_PAIR|' + client_id + '|' + refresh_token + '\n'
            connection.write(command.encode('ascii'))
            connection.flush()
            end=time.monotonic()+35
            confirmed_ip = None
            expected_fingerprint = hashlib.sha256(refresh_token.encode('ascii')).hexdigest()[:16]
            while time.monotonic()<end:
                line=connection.readline().decode('utf-8','replace').strip()
                if line.startswith('SPOTIFY_PAIR_OK|'):
                    parts=line.split('|')
                    if len(parts)!=3 or parts[1]!=expected_fingerprint:
                        sys.exit('Board acknowledgement did not match the Mac token fingerprint; pairing is unverified.')
                    confirmed_ip=parts[2]
                    break
                if line=='SPOTIFY_PAIR_OK':
                    sys.exit('Board is running older firmware. Upload v1.0n2, then run this utility again.')
                if line=='SPOTIFY_PAIR_FAILED':
                    sys.exit('ESP32 refused pairing. Check the USB port and v1.0n2 firmware.')
            if not confirmed_ip:
                sys.exit('No pairing acknowledgement. Close Arduino Serial Monitor and check the USB port.')
    except (OSError, serial.SerialException) as exc:
        sys.exit('USB serial error: '+str(exc))

    # The serial acknowledgement proves NVS on the USB board. Check the
    # running website at the IP reported by that same board as well.
    if not all(part.isdigit() and 0 <= int(part) <= 255 for part in confirmed_ip.split('.')) or len(confirmed_ip.split('.'))!=4:
        sys.exit('USB pairing was acknowledged, but the board did not report a valid Wi-Fi IP.')
    status_url='http://'+confirmed_ip+'/api/spotify/status'
    for attempt in range(6):
        try:
            req=urllib.request.Request(status_url,headers={'Cache-Control':'no-cache'})
            with urllib.request.urlopen(req,timeout=5) as response:
                board=json.load(response).get('spotify',{})
            board_fingerprint=board.get('storedTokenFingerprint','')
            # Spotify may rotate the refresh token immediately after the board
            # first uses it. Its sent fingerprint still proves this exact token
            # was accepted by the same board.
            if board_fingerprint==expected_fingerprint or (
                board.get('sentTokenFingerprint')==expected_fingerprint and
                board.get('lastHttpCode') in (200, 204)
            ):
                print('USB and website token fingerprints match. Pairing verified on '+confirmed_ip+'.')
                print('Visit '+status_url+' to check Spotify polling.')
                return
            if board_fingerprint:
                sys.exit('USB accepted the new token, but the website at '+confirmed_ip+
                         ' reports a different fingerprint ('+board_fingerprint+'). Do not re-pair; report both fingerprints.')
        except (OSError, ValueError) as exc:
            if attempt==5:
                sys.exit('USB accepted the token, but the website could not be verified at '+status_url+': '+str(exc))
        time.sleep(2)
    sys.exit('USB accepted the token, but website verification did not return a fingerprint.')


if __name__ == "__main__":
    try:
        main()
    except KeyboardInterrupt:
        print("\nCancelled. No tokens saved.")
        sys.exit(130)
