#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
mkdir -p build
"dist/Copies Timecode.app/Contents/MacOS/CopiesTimecode" --self-test
clang -O2 -Isrc -I../../vendor/libltc/src tests/ltc_roundtrip.c ../../vendor/libltc/src/{ltc,decoder,encoder,timecode}.c -o build/ltc_roundtrip
./build/ltc_roundtrip
