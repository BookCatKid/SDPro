#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
file=SDPro_V1.0.6_20260525_174828.bin
hash=058e2ebcb9a35bc6a8c4e18a5441a26a88fae74d0e7684053a3bdea496cf529b
printf '%s  %s\n' "$hash" "stock/$file" | shasum -a 256 -c -
