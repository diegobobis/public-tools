#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
build_dir="${PERSONCUT_BUILD_DIR:-build}"
mkdir -p "$build_dir"
xcrun clang++ -std=c++17 -O2 -DGL_SILENCE_DEPRECATION -I../../vendor/ffgl tests/host_test.cpp -framework OpenGL -o "$build_dir/host_test"
"$build_dir/host_test" "$PWD/dist/PersonCutRVM.bundle/Contents/MacOS/PersonCutRVM" actual-infer
# Separate synthetic-mask bundle, never distributed as the real plugin.
xcrun clang++ -std=c++17 -O2 -DGL_SILENCE_DEPRECATION -I../../vendor/ffgl -bundle -Wl,-exported_symbol,_plugMain src/PersonCut.cpp src/FFGLCore.cpp tests/FakeSegmentation.cpp -framework OpenGL -o "$build_dir/SyntheticMask.bundle"
"$build_dir/host_test" "$build_dir/SyntheticMask.bundle" synthetic
