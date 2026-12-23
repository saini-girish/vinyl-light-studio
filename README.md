# Vinyl Light Studio

Vinyl Light Studio turns a physical record into a lighting preset. An ESP32-S3 reads NFC tags, looks up a saved record, and sends that record's colours to Nanoleaf and Philips Hue. Its local web dashboard manages records, layouts, moods and lighting presets. A Roku companion displays what is playing and can control room lighting. Spotify is optional.

**[Open the interactive example](https://vinyl-light-studio-demo.girishsaini216.chatgpt.site)**  
**[Parts list, wiring and assembly](ASSEMBLY.md)**

The example uses the same v1.0u dashboard as the ESP32. Pick a record, open Now Playing, try Palette Carousel, or edit a palette in Configure. The sample records, covers, tracks and Spotify queue are fictional. Commands run in the browser and reset on reload.

## Source

| Path | Contents |
| --- | --- |
| `firmware/VinylLightStudio_ESP32/` | Arduino firmware v1.0u, embedded dashboard, example library and partition layout |
| `roku/` | Roku v0.7 BrightScript and SceneGraph source, with its [setup guide](roku/README_VLS_v0_7.md) and [Roku install ZIP](downloads/Vinyl-Light-Studio-Roku-v0.7.zip) |
| `tools/Spotify_USB_Pairing_Mac.py` | Optional USB pairing utility for a Spotify app you control |
| `tools/discogs_release_export.py` and `tools/download_covers.py` | Optional utilities for reading your own Discogs release list |
| `docs/` | Static example website and assembly page |

This public package uses a configuration template and original sample artwork. Keep bridge credentials, Wi-Fi settings, NFC tag mappings and personal workspace backups on your own device. Hardware and Arduino compilation need verification on the target ESP32-S3 board.

For GitHub Pages, publish `main` from `/docs`. The dashboard also opens locally from `docs/index.html`.

[Assembly guide](ASSEMBLY.md)
