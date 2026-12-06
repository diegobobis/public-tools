#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
mkdir -p build
xcrun clang++ -std=c++17 -O2 -DGL_SILENCE_DEPRECATION -I../../vendor/ffgl tests/host_test.cpp -framework OpenGL -o build/host_test
./build/host_test "$PWD/dist/BurstLoop.bundle/Contents/MacOS/BurstLoop"
