#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
file=SDPro_V1.0.6_20260525_174828.bin
commit=5dc22a11d6ca5ffa8cc2aad103cd82e7c77d7e1d
hash=058e2ebcb9a35bc6a8c4e18a5441a26a88fae74d0e7684053a3bdea496cf529b
mkdir -p stock
tmp=$(mktemp stock/download.XXXXXX)
trap 'rm -f "$tmp"' EXIT
curl --fail --show-error --silent --location --retry 3 \
  "https://raw.githubusercontent.com/JUZIPi-tech/SD_PRO/$commit/$file" -o "$tmp"
printf '%s  %s\n' "$hash" "$tmp" | shasum -a 256 -c -
mv "$tmp" "stock/$file"
