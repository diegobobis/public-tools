#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
build_dir="${BLOCKSHUFFLE_BUILD_DIR:-build}"
mkdir -p "$build_dir"
xcrun clang++ -std=c++17 -O2 -DGL_SILENCE_DEPRECATION -I../../vendor/ffgl tests/host_test.cpp -framework OpenGL -o "$build_dir/host_test"
"$build_dir/host_test" "$PWD/dist/BlockShuffleArea.bundle/Contents/MacOS/BlockShuffleArea"
