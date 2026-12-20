# SD Pro board and pinout

The supported board has an ESP-12F module and a square 240 × 240 ST7789 display. USB-C supplied power on the tested board. No USB serial port appeared on the host. The empty footprint on the reverse does not establish which part belongs there.

![SD Pro component side with display ribbon, antenna and UART pads, and reverse with USB and empty IC footprint](images/board.jpg)

The left photo shows the USB-C connector at the bottom. Count the eight gold ESP-12F pads immediately above it from left to right. RX and TX refer to the ESP8266. The other photo shows the back with USB-C at the top.

## Display signals

| ESP8266 | Signal | Configuration |
|---|---|---|
| GPIO14 | LCD clock | Hardware SPI |
| GPIO13 | LCD data in | MOSI |
| GPIO15 | Chip select | Low during selection |
| GPIO0 | Data or command | Also selects the ROM download mode on reset |
| GPIO2 | LCD reset | Boot strap, leave high during reset |
| GPIO5 | Backlight | Active-low PWM |

The display uses rotation 0 and inversion. The stock initialization table is at address `0x4026A308` in the May image. The mapping follows [SmartClock-OSS's hardware analysis](https://github.com/michaeldale/smartclock-oss/blob/main/docs/specifications/hardware.md) and the tested build uses [TFT_eSPI settings](../platformio.ini). These are functional connections. The power, regulator and USB data routing have not been traced into a full schematic.

## Serial backup and recovery

Use a USB to UART adapter with **3.3 V logic**. Disconnect power while wiring. Supply power through the clock's USB-C port. Leave the adapter's power pins disconnected. Avoid bridging adjacent pads.

| Module pad in left photo | Connection |
|---|---|
| 1 · GND | Adapter GND |
| 4 · GPIO0 | Hold to GND during power-up for the ROM loader, then release |
| 7 · RX | Adapter TX |
| 8 · TX | Adapter RX |

Verify your board against the [ESP-12F pinout](https://fccid.io/m/afc6111ae3758e2bd7534c14029bb7cff69fd8e61b57893c9aef09c7d8a04609.pdf) before wiring. The physical recovery sequence is based on [Espressif's serial documentation](https://docs.espressif.com/projects/esptool/en/latest/esp8266/esptool/serial-connection.html). Only the Wi-Fi route was exercised on the test board.

With esptool 5, set PORT to your adapter path. Confirm the chip and 4 MiB flash size before continuing.

```sh
esptool --chip esp8266 --port "$PORT" flash-id
esptool --chip esp8266 --port "$PORT" read-flash 0 0x400000 sdpro-backup.bin
```

Keep a full backup private. It can contain Wi-Fi passwords and other personal data. Re-enter the bootloader if the adapter resets the clock between commands.

**Last resort.** If the firmware cannot boot, restore your own verified full backup with the following command. It overwrites the entire flash.

```sh
esptool --chip esp8266 --port "$PORT" write-flash 0x0 sdpro-backup.bin
```

If you have only the May vendor application, writing it at offset zero can replace the program while leaving later sectors alone. It cannot reconstruct a lost filesystem. Do not erase the entire chip for an application-only repair. Release GPIO0 and power-cycle for normal boot.

In Cove, the UART console uses 115200 8N1. Send `?` for status or `r` to start the rescue access point.
