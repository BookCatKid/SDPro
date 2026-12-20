# SD Pro firmware comparison and Wi-Fi update limits

ESP-12F / ESP8266 · [Hardware](hardware.md) · [Wireless restore test](round-trip.md)

**The test unit matched the May 25 build of SD Pro V1.0.6.** Its web responses and boot label distinguish it from every other published image in the [vendor repository](https://github.com/JUZIPi-tech/SD_PRO). The comparison below uses the vendor binaries. An independent byte comparison with the installed flash would require a readback.

## How the device identified itself

The live homepage linked directly to JUZIPi-tech/SD_PRO. Its configuration response had no version field. The last theme in the clock's JSON response was spelled “Flip Clock” and the version URL returned HTTP 404. The display independently showed “SD Pro V1.0.6”. The theme names are in the firmware's compiled table. The two old builds have the same distinctive typo.

| Image linked at its original commit | Bytes | Boot label | Theme 6 | Version route |
|---|---:|---|---|---|
| [March 6](https://github.com/JUZIPi-tech/SD_PRO/blob/8abdefbe397afb8bb93f93a14a577b010380cec7/SDP_V1.0.6_20260306_120509.bin) | 488,000 | SDP V1.0.6 | Filp Clock | Absent |
| [April 23](https://github.com/JUZIPi-tech/SD_PRO/blob/4011d2e59b43ae44b09069779e09305a8ebfca25/SDPro_V1.0.4_20260423_135657.bin) | 487,984 | SD Pro V1.0.4 | Filp Clock | Absent |
| [May 25](https://github.com/JUZIPi-tech/SD_PRO/blob/5dc22a11d6ca5ffa8cc2aad103cd82e7c77d7e1d/SDPro_V1.0.6_20260525_174828.bin) | 488,304 | SD Pro V1.0.6 | Flip Clock | Absent |
| [June 11](https://github.com/JUZIPi-tech/SD_PRO/blob/bc16088347ef12723856610c7acf90c90cb7a34b/SDP_V1.1.8_20260611_174037.bin) | 489,504 | SD EN V1.1.8 | Flip Clock | Present |

Dates are from the filenames. The vendor added the June image to the repository on November 19. The May vendor image has the same SHA-256 as the [third-party copy](https://github.com/visued/smart-clock/tree/main/assets/original) previously checked.

## What changed from May to June

The comparison parses the ESP8266 image headers and segments, compares the data and disassembles the Xtensa code. Addresses beginning with 0x40 below are processor addresses unless labeled as file offsets.

- **Version reporting.** The June route registration at `0x4020F570` connects `/version` to `0x402129BC`. The handler returns HTTP 200 and the plain-text string `SD EN V1.1.8`. The May boot label is at file offset `0x7610B`.
- **Time sync.** The June code at `0x4020FD74` increments a retry counter and rotates through six fixed IP addresses and pool.ntp.org. It allows 14 retries before a one-minute pause. The May image has simpler timeout handling.
- **Time zone.** At `0x40207978` the June boot code bounds the stored offset to UTC−12 through UTC+14 and defaults to UTC+8 when invalid. It also includes local switching between PC and weather time zones.
- **Boot and update.** The first 4,088 bytes match exactly, including the 3,584-byte eboot program. The final eight bytes of that sector carry per-image metadata. The 237-byte upload callbacks share 222 bytes at corresponding positions. Their disassembled instructions match after normalizing relocated addresses. Both use the same upload limit and filesystem map.
- **Size.** The extra 1,200 bytes break down into 784 bytes of flash-mapped code/data and 416 bytes of RAM initialization data. The two executable RAM segments have unchanged lengths. The files contain the bootloader and application. They do not include the device's full filesystem.

## What happens during a Wi-Fi update

1. The live page offers a .bin file picker. Its JavaScript requires a filename starting with `SDP`, asks for confirmation and posts the file as multipart field `update` to `/update_ota`. It treats HTTP 200 as success. The progress bar tracks upload to the clock.
2. The May firmware registers the route at `0x4020F404`. Its upload handler starts at `0x40206E74`. The handler selects Arduino's application update mode, command 0. The filesystem mode is a separate code path.
3. The clock rounds the current sketch up to 4 KiB, reserves one further sector and computes the staging budget. The May image rounds to `0x78000`. That leaves `0x87000` bytes (540 KiB) with the staging area beginning at `0x79000`. See `0x4021E160`, `0x40206EB4` and `0x4021F7AD`.
4. **Keep the stock upload at or below 524,288 bytes (512 KiB).** The May handler compares bytes already written plus the incoming chunk against `0x80000` at `0x40206EEF`. The June equivalent is `0x40206F23`. This is a per-chunk check and can skip data, so an oversized file may be incomplete even when the upload progress reaches 100%. The 540 KiB staging calculation alone overstates the usable budget.
5. Finalization at `0x40206F45` calls the updater with the actual written length. The updater checks the image format and sets up a boot copy to flash offset zero at `0x4021FC79–0x4021FC8D`. The completion callback at `0x402126B4` sends HTTP 200 or 500, delays and restarts. The bootloader performs the copy on reboot. Only a successful boot and functional check establish that the replacement runs.
6. Both the image check at `0x4021FA54` and bootloader at `0x4010F269` recognize gzip. The bootloader calls its gzip parser at `0x4010F2FD`. This is binary evidence only. The web picker targets .bin files. An expanded image must fit its layout and allow safe copying and subsequent updates. For a first install, prefer a compatible uncompressed build within the cap.

## What can change

| Goal | Practical route |
|---|---|
| Photos, themes, display settings, time and weather | Built-in web controls |
| Replace the clock, rendering, web interface, Wi-Fi logic or Home Assistant integration | Compatible OTA firmware with its own updater and recovery interface |
| Preserve photos, web assets and configuration | Retain the 4m3m LittleFS layout and avoid formatting on mount failure. New software must understand the stored files to use them. |
| Larger builds or a different filesystem layout | A purpose-built intermediate updater can manage a migration over Wi-Fi. Plan storage and recovery before changes. The stock uploader has no whole-chip restore mode. |
| Exact factory-state backup before replacement, whole-chip restore or recovery after losing all working update paths | Use a 3.3 V UART adapter. USB-C provided power and the Mac showed no USB serial bridge. |

**Flash map.** Both images declare 4 MiB, DIO and 40 MHz. The application and update staging share the first MiB. LittleFS spans offsets `0x100000` through `0x3F9FFF` with 256-byte pages and 8 KiB blocks. Its 3,121,152-byte size exactly matches the live photo manager. That page reported 1,220,608 bytes free. Those bytes belong to LittleFS. EEPROM emulation has a separate sector at `0x3FB000`. A replacement program can modify those regions after boot.

**Going back.** Cove accepts the exact May application through its dedicated Restore option. A full factory-state restoration also needs the original device data. A separate offline comparison ran the unmodified [SmartClock-OSS v1.3.2 header validator](https://github.com/michaeldale/smartclock-oss/blob/v1.3.2/include/firmware_validation.h) offline on all four vendor files. It rejected all four. It reads length at file offset `0x1010`, whereas these images carry their length at `0xFF8`. Its stock web updater therefore cannot directly roll back to these files. If rollback matters, choose the replacement updater accordingly.

## Reproducibility

SHA-256 values below identify the downloaded images. They do not measure the running device.

| Build | SHA-256 |
|---|---|
| March | `8a894764522af8ede5a1f909f958be576dee7dba0685a0acb3b5d8bbd1904d2d` |
| April | `60f0a6d0b52e4afe99e149f7eb6162a75f7da804bef009c563d7750d7a2e18ce` |
| May | `058e2ebcb9a35bc6a8c4e18a5441a26a88fae74d0e7684053a3bdea496cf529b` |
| June | `9a21d6285dd2e9830ddd626b9c1bdd986c32c3d4defcfa36b0bd4c9178b6e373` |

Reference implementations used to interpret the disassembly include the ESP8266 Arduino [Updater](https://github.com/esp8266/Arduino/blob/3.1.2/cores/esp8266/Updater.cpp), [eboot](https://github.com/esp8266/Arduino/blob/3.1.2/bootloaders/eboot/eboot.c) and [OTA documentation](https://arduino-esp8266.readthedocs.io/en/latest/ota_updates/readme.html). The [SmartClock-OSS first-install record](https://github.com/michaeldale/smartclock-oss/blob/v1.3.2/docs/decisions/2026-10-05-first-flash-over-stock.md) documents an independent Wi-Fi installation on another V1.0.6 clock. See the [round-trip record](round-trip.md) for the Cove hardware test.
