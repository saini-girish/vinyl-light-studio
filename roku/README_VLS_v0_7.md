# Vinyl Light Studio Roku v0.7 — Theatre Mode

1. Upload the matching ESP32 v1.0u firmware first, keeping your working settings and stored data.
2. Sideload the [Roku install ZIP](../downloads/Vinyl-Light-Studio-Roku-v0.7.zip) through the Roku Developer Application Installer.
3. Press **Rewind** to turn the Kitchen Hue lights physically off. Press it again to restore the current scene or standby. Press **Fast Forward** to do the same for Bedroom Hue. These actions do not change your saved Hue room preferences.
4. Press **Replay** (the circular arrow left of `*`) to enter Theatre Mode: twelve light-colour columns fill the screen from top to bottom, hiding the header, artwork, and tracklist. Press **Replay** again to return to Now Playing. **Left** and **Right** still toggle the Kitchen and Bedroom scene preferences. Other controls remain: **OK** for standby/restore, **Up** to expand the tracklist/queue, **Down** to hide incomplete lists, **Play/Pause** for the light-colour theme, and `*` to set the ESP32 address.
5. If a physical power command remains queued, inspect `hueTogglePending`, `bedroomTogglePending`, `hueMessage`, and `bedroomMessage` at the ESP32 `/api/status` URL.
6. When explicit standby is active, Roku shows Standby even if Spotify is still playing. Selecting a vinyl or resuming Spotify lighting on the website releases the hold.
