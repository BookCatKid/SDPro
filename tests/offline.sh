#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
fw=${PLATFORMIO_CORE_DIR:-$HOME/.platformio}/packages/framework-arduinoespressif8266
uz=$fw/tools/sdk/uzlib/src
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
app=${1:-.pio/build/sdpro/firmware.bin}
stock=${2:-stock/SDPro_V1.0.6_20260525_174828.bin}
g++ -std=c++17 -Iinclude -Wno-deprecated-declarations tests/check.cpp -lcrypto -o "$tmp/check"
"$tmp/check" app "$app"
"$tmp/check" stock "$stock"
sed -n '/^uint8_t read_flash_byte(/,/^int main()/{ /^int main()/!p; }' "$fw/bootloaders/eboot/eboot.c" > "$tmp/raw.inc"
for lib in tinflate tinfgzip crc32 adler32; do
  gcc -I"$uz" -c "$uz/$lib.c" -o "$tmp/$lib.o"
done
g++ -std=c++17 -Iinclude -I"$tmp" -I"$uz" -Wno-deprecated-declarations tests/copy.cpp "$tmp"/*.o -lcrypto -o "$tmp/copy"
"$tmp/copy" "$app" "$stock"
