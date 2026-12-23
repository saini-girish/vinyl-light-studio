# Parts list and assembly

## Parts list

| Qty. | Part | Notes |
| --- | --- | --- |
| 1 | Freenove ESP32-S3 Board Lite, 16 MB flash with OPI PSRAM | The firmware is set up for the 16 MB board and the included partition table. Verify your specific board's memory before flashing. |
| 1 | PN532 NFC reader breakout with SPI support | Use the breakout's 3.3 V-compatible wiring and SPI selector settings. |
| 6 | Jumper wires | Four SPI signals plus power and ground. Match the connectors on your breakout and ESP32. |
| 1+ | ISO/IEC 14443A NFC tags, such as NTAG213 stickers | Put one on each outer record sleeve you want to identify. Map one tag before adding the rest. |
| 1 | USB data cable matched to your ESP32 board | Used for power, flashing and the serial console. |
| 7 | Nanoleaf panels in one controller installation | Use the compatible Nanoleaf controller, panel connectors, mounting hardware and manufacturer-supplied power supply. Set the logical panel order to match your actual layout. |
| 1 | 2.4 GHz Wi-Fi network | Keep the ESP32, browser and any optional bridges or streamers on the same local network. |
| Optional | Philips Hue Bridge and colour-capable Hue lights | The original setup used two kitchen lights and three bedroom lights. Pair them to Hue first, then assign the lights in Vinyl Light Studio. |
| Optional | Roku and compatible TV | For the Now Playing companion and Theatre Mode. |
| Optional | Ventilated enclosure or nonconductive mount | Keep metal away from the reader antenna. Secure the boards and avoid pinching the cable. |

## Wire the NFC reader

Unplug USB before connecting wires. Put the PN532 in **SPI** mode using its manufacturer's board-specific switch or jumper instructions. On boards with MOSI and MISO markings, connect like-named SPI signals.

| PN532 pin | ESP32-S3 pin |
| --- | --- |
| SCK | GPIO 12 |
| MISO | GPIO 13 |
| MOSI | GPIO 11 |
| SS / CS | GPIO 10 |
| GND | GND |
| 3.3 V supply input | 3V3, for a breakout that specifies this supply |

Check the exact breakout pinout before applying power. Keep the signal lines at 3.3 V, and use the lighting manufacturers' power supplies for the panels and bulbs. The ESP32 only sends network commands to the lights.

[Adafruit PN532 SPI wiring reference](https://learn.adafruit.com/adafruit-pn532-rfid-nfc/breakout-wiring)

## Flash and test

1. Install Arduino IDE 2, the **esp32 by Espressif Systems** board package, **ArduinoJson**, and **Adafruit PN532** through Library Manager. Include the dependencies the library manager offers.
2. Open `firmware/VinylLightStudio_ESP32/VinylLightStudio_ESP32.ino`. Copy `Config.example.h` to `Config.local.h` beside the sketch. Fill in your Wi-Fi and set a unique fallback access-point password. Fill in the optional bridge settings only for hardware you use. Set the Nanoleaf panel IDs in the same sequence as the seven tiles in your layout.
3. Select your ESP32-S3 board and its USB port. For the Freenove build, use **16 MB flash** and **OPI PSRAM**. Keep the included `partitions.csv` beside the sketch. On an existing installation, export a backup and leave **Erase All Flash Before Sketch Upload** disabled.
4. Verify and upload over USB. Open **Serial Monitor at 115200 baud**. Look for the PN532 ready message and the board's local IP address. Open that address in a browser. The firmware also advertises `http://vinyl-light-studio.local` when mDNS is available.
5. In the dashboard, select a sample record and confirm the panel colours appear in the expected positions. Add your own record, scan one tag, assign its displayed UID to that record, and save. Scan it again to test the lighting change. Move it away to test standby.
6. If you use Hue, configure the two kitchen light IDs in `Config.local.h`. For bedroom lights, open **Configure**, discover your Hue lights, and assign the three positions. Test one room at a time.
7. For Spotify, use the USB pairing utility with your own Spotify app and the redirect URI shown by the utility. For Roku, follow the companion guide and enter your ESP32's local IP with the Roku remote's **`*`** button.

Keep the ESP32 dashboard on your local network. The public example uses simulated controls and can be tried independently of the hardware.

[Interactive example](https://vinyl-light-studio-demo.girishsaini216.chatgpt.site) · [Roku guide](roku/README_VLS_v0_7.md)
