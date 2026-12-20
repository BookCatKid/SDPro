# Cove for the SD Pro

Cove is replacement firmware for the **ESP8266 SD Pro weather clock**. It shows the time and a message from Home Assistant on the 240 × 240 display. You can install it from the vendor's web page and return to the original May V1.0.6 firmware over Wi-Fi.

[Download Cove](https://github.com/BookCatKid/SDPro/releases/latest) · [Hardware and UART](docs/hardware.md) · [Firmware comparison](docs/firmware.md) · [Hardware test](docs/round-trip.md)

![SD Pro PCB with labeled USB-C, display and serial connections](docs/images/board.jpg)

## Check your clock first

**Tested on one SD Pro running the May 25, 2026 build of V1.0.6.** The startup screen reads “SD Pro V1.0.6”, the last theme is spelled “Flip Clock”, and the updater links to [JUZIPi-tech/SD_PRO](https://github.com/JUZIPi-tech/SD_PRO). Another release also says V1.0.6 but spells the theme “Filp Clock”. Check the [comparison table](docs/firmware.md) before installing.

The board should have an ESP-12F and 4 MiB of flash. Do not use this image on an ESP32, ESP32-C2 or a look-alike identified only by its enclosure. Opening the case is unnecessary for a Wi-Fi update.

## Install over Wi-Fi

1. Save both **SDPro_Cove_1.1.0.bin** from [the release](https://github.com/BookCatKid/SDPro/releases/tag/v1.1.0) and the [original May firmware](https://raw.githubusercontent.com/BookCatKid/SDPro/main/stock/SDPro_V1.0.6_20260525_174828.bin). Compare their SHA-256 hashes with the [tested files](docs/round-trip.md). Keep the original file accessible offline.
2. If you need a complete snapshot of the device, [back up the flash over UART](docs/hardware.md) before the first install. The original download contains the vendor program and bootloader. It cannot reconstruct lost photos or personal settings.
3. Keep power steady. Open the local address shown by the clock, select **Firmware Update (OTA)**, choose the Cove binary and press **Start Update**. Keep the filename unchanged. Wait through the reboot.
4. Save the 12-character key shown on the display. Join the displayed Cove network and open [192.168.4.1](http://192.168.4.1/). Use the same device key to unlock the page. Stay connected even if your phone reports no internet.
5. Save your 2.4 GHz Wi-Fi details. The clock restarts and displays its local IP. If it cannot connect within about 35 seconds it returns to setup. You can check the version at `/version` and compare `/firmware.sha256` with the release checksum.

Every new installation generates a key on the device. Normal Cove updates keep the key. Record it privately before leaving setup.

## Use the display

Choose **Clock and status** or **Home Assistant message**. You can change brightness, 12/24-hour format and time zone. The default is US Pacific time with daylight saving. The clock synchronizes over NTP. The vendor weather and photo apps are available again after restoring stock.

For Home Assistant, enable MQTT discovery, enter your broker's local IPv4 address and credentials under **Home Assistant**, and save. The **Display message** text entity accepts up to 44 printable ASCII characters. An automation can send the outdoor temperature, current track or a short reminder. To publish directly, send text to `cove/<device>/message/set`, replacing `<device>` with the exact Cove name on screen. Retain the command to replay it on reconnect.

Use a trusted network. The portal uses HTTP and the optional MQTT connection is unencrypted. Keep these services off the public internet. The device stores network settings in local flash. Install only firmware from sources you trust. The Cove image checks detect accidental corruption and incompatible layouts. They do not authenticate a publisher.

## Update or restore

Open **Firmware and recovery** in the local portal.

- **Install Cove update** accepts compatible, uncompressed Cove binaries up to 480 KiB.
- **Restore stock V1.0.6** accepts only [SDPro_V1.0.6_20260525_174828.bin](https://raw.githubusercontent.com/BookCatKid/SDPro/main/stock/SDPro_V1.0.6_20260525_174828.bin). Cove checks the staged file against the vendor SHA-256, clears its own settings and schedules the copy on reboot. If the final step fails, Cove may come back in setup mode.

Wait for the clock to boot before removing power. Returning to stock removes Cove's recovery mode. Reinstalling Cove after a restore generates a fresh key and requires Wi-Fi setup again. Forget the old network on your phone if it remembers an outdated password.

### Recover a clock you cannot reach

Only power-cycle once any firmware write and reboot have finished. Never interrupt an update.

1. Start unplugged. Power the clock for about six seconds, unplug it, then repeat once.
2. On the third boot, leave it connected. Look for a network ending in `-Rescue`. The screen stays blank because this boot skips display initialization. Join with the **same device key** and open [192.168.4.1](http://192.168.4.1/).
3. If you lost the key and the panel works, turn the clock off within the first 25 seconds of the third boot and turn it on a fourth time. The fourth boot displays the rescue network and key. A stable boot resets the count after 25 seconds.
4. Use the portal to restore stock, install a corrected build or restart normally. If the processor cannot reach Cove's startup code, use [serial recovery](docs/hardware.md).

## Build and verify

From a checkout with Python 3.12 and an active virtual environment, run the following commands.

```sh
python -m pip install platformio==6.2.0
pio run -e sdpro
bash tests/vendor.sh
bash tests/offline.sh
```

The build writes `.pio/build/sdpro/firmware.bin`. Use a filename beginning with `SDP` for the vendor page. The test scripts use a Linux host with GCC, G++, OpenSSL headers and shasum. The vendor test verifies the SHA-256 of the bundled [stock backup](stock/SDPro_V1.0.6_20260525_174828.bin) offline. The offline test validates both images and exercises the ESP8266 Arduino bootloader copy routine against RAM. CI publishes only Cove and its checksum.

## License

The original Cove code and documentation are available under the [MIT License](LICENSE). ESP8266 Arduino, TFT_eSPI and PubSubClient have [separate licenses](licenses/).

The [stock backup](stock/SDPro_V1.0.6_20260525_174828.bin) is an unmodified copy of [JUZIPi-tech’s May 25 firmware](https://raw.githubusercontent.com/JUZIPi-tech/SD_PRO/5dc22a11d6ca5ffa8cc2aad103cd82e7c77d7e1d/SDPro_V1.0.6_20260525_174828.bin) for wireless recovery. The vendor retains its rights to the binary. Cove’s MIT license does not cover it.
