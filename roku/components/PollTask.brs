' Background poller — strictly ONE request in-flight at a time.
' The ESP32 WebServer is single-threaded; back-to-back requests queue up and time out.
' Strategy: finish a request, wait MIN_GAP_MS, then pick the next thing that is due.

sub init()
    m.top.functionName = "pollLoop"
end sub

' ---------- constants ----------
function MIN_GAP_MS() as integer : return 600 : end function   ' breathing room for the ESP32
function STATUS_MS() as integer  : return 5000 : end function  ' /api/status cadence
function ALBUM_MS()  as integer  : return 1200000 : end function ' /api/albums (20 min)
function TRACK_MS()  as integer  : return 60000 : end function  ' /api/tracklist (1 min)
function SPOT_MS()   as integer  : return 2500 : end function   ' ESP32 polls Spotify every ~5s
function QUEUE_MS()  as integer  : return 15000 : end function  ' /api/spotify/queue
function REQ_TMO()   as integer  : return 5000 : end function   ' per-request timeout

' ---------- state ----------
sub resetState()
    m.nextStatus  = 0
    m.nextAlbums  = 0
    m.nextAlbumRetry = 0
    m.nextTracks  = 0
    m.nextSpotify = 0
    m.nextQueue   = 0
    m.trackIdx    = -2
    m.sel         = -1
    m.failures    = 0
    m.connected   = false
    m.connReported = invalid
    m.albumMap    = {}
    m.albumOffset = 0
    m.albumLoading = false
    m.albumVersion = "0"
    m.spotifyHasTrack = false
    m.spotifyTrackId = ""
    m.lastRequestDone = 0
end sub

' ---------- main loop ----------
sub pollLoop()
    port = CreateObject("roMessagePort")
    m.top.observeField("host", port)
    m.top.observeField("poke", port)
    clock = CreateObject("roTimespan")
    m.clock = clock
    resetState()

    while true
        host = m.top.host
        now  = clock.TotalMilliseconds()
        if host <> "" and (now - m.lastRequestDone) >= MIN_GAP_MS()
            tick(host, now)
        end if
        msg = wait(400, port)
        if type(msg) = "roSGNodeEvent"
            f = msg.getField()
            if f = "host"
                resetState()
            else if f = "poke"
                m.nextStatus  = 0
                m.nextSpotify = 0
            end if
        end if
    end while
end sub

' ---------- serial request picker ----------
' Only ONE request is made per tick() call; the next tick happens >=400ms later,
' and MIN_GAP_MS is enforced on top of that, so the ESP32 always has time to breathe.
sub tick(host as string, now as integer)
    base = "http://" + host

    ' Priority 1: status (always first; gates everything else)
    if now >= m.nextStatus
        doStatus(base, now)
        return
    end if
    if not m.connected then return

    ' Live Spotify gets precedence over library refreshes.
    if m.sel < 0 and now >= m.nextSpotify
        doSpotify(base, now)
        return
    end if

    if m.sel < 0 and m.spotifyHasTrack and now >= m.nextQueue
        doQueue(base, now)
        return
    end if

    if m.sel >= 0 and (m.sel <> m.trackIdx or now >= m.nextTracks)
        doTracklist(base, now)
        return
    end if

    ' Only one album page per tick. The older all-pages loop held the task
    ' for tens of seconds and starved Spotify and status requests.
    missing = (m.sel >= 0 and not m.albumMap.DoesExist(m.sel.ToStr()))
    if m.albumLoading or now >= m.nextAlbums or (missing and now >= m.nextAlbumRetry)
        doAlbumPage(base)
        return
    end if
end sub

' ---------- individual fetches ----------
sub doStatus(base as string, now as integer)
    r = vlsHttp("GET", base + "/api/status", REQ_TMO())
    m.lastRequestDone = m.clock.TotalMilliseconds()
    if r.ok and type(r.data) = "roAssociativeArray"
        d = r.data
        m.failures = 0
        st = {
            selectedIndex:        vlsInt(d.selectedIndex, -1)
            lastChosenAlbumIndex: vlsInt(d.lastChosenAlbumIndex, -1)
            hueEnabled:           vlsBool(d.hueEnabled)
            huePowerOff:          vlsBool(d.huePowerOff)
            hueTogglePending:     vlsBool(d.hueTogglePending)
            hueConfigured:        vlsBool(d.hueConfigured)
            bedroomEnabled:       vlsBool(d.bedroomEnabled)
            bedroomPowerOff:      vlsBool(d.bedroomPowerOff)
            bedroomTogglePending: vlsBool(d.bedroomTogglePending)
            bedroomConfigured:    vlsBool(d.bedroomConfigured)
        }
        m.sel = st.selectedIndex
        m.top.status = st
        setConnection(true, "", base)
    else
        m.failures = m.failures + 1
        err = r.error
        if err = invalid or err = "" then err = "No response from ESP32"
        setConnection(false, err, base)
    end if
    m.nextStatus = m.lastRequestDone + STATUS_MS()
end sub

sub doAlbumPage(base as string)
    if not m.albumLoading
        m.albumLoading = true
        m.albumOffset = 0
        m.albumMap = {}
        m.albumVersion = m.clock.TotalMilliseconds().ToStr()
    end if
    r = vlsHttp("GET", base + "/api/albums?offset=" + m.albumOffset.ToStr() + "&limit=6", REQ_TMO())
    m.lastRequestDone = m.clock.TotalMilliseconds()
    if not r.ok or type(r.data) <> "roAssociativeArray"
        m.albumLoading = false
        m.nextAlbums = m.lastRequestDone + 20000
        m.nextAlbumRetry = m.nextAlbums
        return
    end if
    if type(r.data.albums) = "roArray"
        for each a in r.data.albums
            if type(a) = "roAssociativeArray" and not vlsBool(a.deleted)
                idx = vlsInt(a.index, -1)
                if idx >= 0
                    m.albumMap[idx.ToStr()] = {
                        index: idx
                        title: vlsStr(a.title)
                        artist: vlsStr(a.artist)
                        colors: stringList(a.colors)
                        hueColors: stringList(a.hueColors)
                        bedroomColors: stringList(a.bedroomColors)
                    }
                end if
            end if
        end for
    end if
    ' Publish each page so the selected vinyl need not wait for the others.
    m.top.albums = { map: m.albumMap, coverVersion: m.albumVersion }
    nextOffset = vlsInt(r.data.nextOffset, -1)
    if vlsBool(r.data.complete) or nextOffset <= m.albumOffset
        m.albumLoading = false
        m.nextAlbums = m.lastRequestDone + ALBUM_MS()
        m.nextAlbumRetry = m.lastRequestDone + 20000
    else
        m.albumOffset = nextOffset
    end if
end sub

sub doTracklist(base as string, now as integer)
    idx = m.sel
    r = vlsHttp("GET", base + "/api/tracklist?index=" + idx.ToStr(), REQ_TMO())
    m.lastRequestDone = m.clock.TotalMilliseconds()
    m.trackIdx = idx
    if r.ok and type(r.data) = "roAssociativeArray"
        m.top.tracklist = { index: idx, sides: cleanSides(r.data.sides) }
        m.nextTracks = m.lastRequestDone + TRACK_MS()
    else
        m.nextTracks = m.lastRequestDone + 8000
    end if
end sub

sub doSpotify(base as string, now as integer)
    r = vlsHttp("GET", base + "/api/spotify/status", REQ_TMO())
    m.lastRequestDone = m.clock.TotalMilliseconds()
    if r.ok and type(r.data) = "roAssociativeArray" and type(r.data.spotify) = "roAssociativeArray"
        s = r.data.spotify
        sp = {
            paired:     vlsBool(s.paired)
            playing:    vlsBool(s.playing)
            title:      vlsStr(s.title)
            artist:     vlsStr(s.artist)
            album:      vlsStr(s.album)
            artworkUrl: vlsStr(s.artworkUrl)
            trackId:    vlsStr(s.trackId)
            colors:        stringList(s.colors)
            hueColors:     stringList(s.hueColors)
            bedroomColors: stringList(s.bedroomColors)
        }
        m.spotifyHasTrack = (sp.title <> "")
        if sp.trackId <> m.spotifyTrackId
            m.spotifyTrackId = sp.trackId
            m.nextQueue = 0
            m.top.queue = { queue: [], message: "Loading Spotify queue…" }
        end if
        m.top.spotify = sp
    end if
    m.nextSpotify = m.lastRequestDone + SPOT_MS()
end sub

sub doQueue(base as string, now as integer)
    r = vlsHttp("GET", base + "/api/spotify/queue", REQ_TMO())
    m.lastRequestDone = m.clock.TotalMilliseconds()
    if r.ok and type(r.data) = "roAssociativeArray"
        items = []
        if type(r.data.queue) = "roArray"
            for each t in r.data.queue
                if type(t) = "roAssociativeArray"
                    items.Push({ title: vlsStr(t.title), artist: vlsStr(t.artist), durationMs: vlsInt(t.durationMs, 0) })
                end if
            end for
        end if
        m.top.queue = { queue: items, message: vlsStr(r.data.message) }
    end if
    m.nextQueue = m.lastRequestDone + QUEUE_MS()
end sub

' ---------- connection ----------
sub setConnection(ok as boolean, err as string, base as string)
    m.connected = ok
    ' Always write so the scene knows a new attempt has completed.
    m.top.connection = { ok: ok, error: err, host: base.Replace("http://","") }
end sub

' ---------- helpers ----------
function stringList(v as dynamic) as object
    out = []
    if type(v) = "roArray"
        for each s in v
            out.Push(vlsStr(s))
        end for
    end if
    return out
end function

function cleanSides(v as dynamic) as object
    sides = []
    if type(v) <> "roArray" then return sides
    for each side in v
        if type(side) = "roAssociativeArray"
            songs = []
            if type(side.songs) = "roArray"
                for each t in side.songs
                    if type(t) = "roAssociativeArray"
                        songs.Push({ title: vlsStr(t.title), durationSec: vlsInt(t.durationSec, 0) })
                    end if
                end for
            end if
            sides.Push({ name: vlsStr(side.name), songs: songs })
        end if
    end for
    return sides
end function
