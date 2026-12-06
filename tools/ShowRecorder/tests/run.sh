#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
TEST_BINARY="$(mktemp -t show-recorder-tests)"
clang -O1 -g -Wno-deprecated-declarations -fobjc-arc -I../../vendor/libltc/src tests/test.m src/{OSC,Session}.m ../../vendor/libltc/src/{ltc,decoder,encoder,timecode}.c -framework Cocoa -framework AVFoundation -framework CoreAudio -framework AudioUnit -framework QuartzCore -o "$TEST_BINARY"
"$TEST_BINARY"
