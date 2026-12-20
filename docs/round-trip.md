# Hardware test record

This test used one 4 MiB SD Pro with an ESP-12F and 240 × 240 display. All firmware transfers went over Wi-Fi. USB-C supplied power. The clock stayed on the same network address until fresh provisioning.

| Step | Observation |
|---|---|
| Private development build → Cove 1.1.0 | After the update, the clock rejoined Wi-Fi, served the new version and returned a SHA-256 calculated from its active flash image. It matched the file below. |
| Cove 1.1.0 → May SD Pro V1.0.6 | The dedicated restore handler verified the staged vendor file. After reboot the vendor web UI and JavaScript matched the original fingerprints. The version route again returned 404. The theme list included “Flip Clock”. |
| Check storage | Before replacing stock and after restoring it, the photo manager reported 3,121,152 total and 1,900,544 used bytes. This checks volume availability and reported use. Individual files were not compared byte for byte. |
| May SD Pro V1.0.6 → Cove 1.1.0 | The restored vendor updater accepted the same Cove image. After reboot the device advertised its Cove setup network and displayed a fresh key. Once provisioned, the same clock rejoined the home network. Its version was Cove 1.1.0 and its active flash SHA-256 matched the release file again. |

## Images used

| Image | Size in bytes | SHA-256 |
|---|---:|---|
| SDPro_Cove_1.1.0.bin | 359,904 | `ffffbb4ae45433183257f351afca427e213afb3bb59be9d6ebe383eed2c3b23f` |
| SDPro_V1.0.6_20260525_174828.bin | 488,304 | `058e2ebcb9a35bc6a8c4e18a5441a26a88fae74d0e7684053a3bdea496cf529b` |

## What the test covers

The stock checks used the web application, its assets and the JSON returned by the live device. The stock firmware does not report an image digest. Cove reports the hash of its active image at `/firmware.sha256`. The offline test independently runs the ESP8266 Arduino eboot copy routine against a RAM buffer and compares the vendor bytes after the copy.

This test did not simulate a power interruption on the hardware, replace a missing filesystem or use the serial loader. Different hardware sold under similar names may require a different image.
