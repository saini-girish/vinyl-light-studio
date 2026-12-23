# Vinyl Light Studio

Vinyl Light Studio turns a physical record into a lighting preset. An ESP32-S3 reads NFC tags, looks up the saved record, and sends its colours to Nanoleaf and Philips Hue lights. The local web dashboard manages records, layouts, moods, and lighting presets. The Roku companion displays what’s playing, shows album artwork, and can control room lighting. With the optional Spotify integration, the system automatically detects the current track, extracts a palette from its album artwork, and adapts the smart lights as playback changes.

**[Download the HTML demo](docs/index.html)** and open it in a browser.  
**[Parts list, wiring and assembly](ASSEMBLY.md)**

The example uses the same v1.0u dashboard as the ESP32. Pick a record, open Now Playing, try Palette Carousel, or edit a palette in Configure. The example includes the saved 47-record collection, artwork, palettes, and available tracklists. Spotify playback is simulated. Commands run in the browser and reset on reload.

## Source

| Path | Contents |
| --- | --- |
| `firmware/VinylLightStudio_ESP32/` | Arduino firmware v1.0u, embedded dashboard, example library and partition layout |
| `roku/` | Roku v0.7 BrightScript and SceneGraph source, with its [setup guide](roku/README_VLS_v0_7.md) and [Roku install ZIP](downloads/Vinyl-Light-Studio-Roku-v0.7.zip) |
| `tools/Spotify_USB_Pairing_Mac.py` | Optional USB pairing utility for a Spotify app you control |
| `tools/discogs_release_export.py` and `tools/download_covers.py` | Optional utilities for reading your own Discogs release list |
| `docs/` | Static example website and assembly page |

The firmware uses a configuration template and example artwork. Keep bridge credentials, Wi-Fi settings, NFC tag mappings and personal workspace backups on your own device. Hardware and Arduino compilation need verification on the target ESP32-S3 board.

For GitHub Pages, publish `main` from `/docs`. The dashboard also opens locally from `docs/index.html`.

[Assembly guide](ASSEMBLY.md)
