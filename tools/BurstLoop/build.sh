#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
mkdir -p build dist/BurstLoop.bundle/Contents/MacOS
sdk="$(xcrun --sdk macosx --show-sdk-path)"
for arch in arm64 x86_64; do
  target=11.0
  xcrun clang++ -std=c++17 -O2 -DNDEBUG -DGL_SILENCE_DEPRECATION -Wno-deprecated-declarations \
    -arch "$arch" -mmacosx-version-min="$target" -isysroot "$sdk" \
    -I../../vendor/ffgl -bundle -Wl,-exported_symbol,_plugMain -framework OpenGL \
    src/BurstLoop.cpp src/FFGLCore.cpp -o "build/BurstLoop.$arch"
done
xcrun lipo -create build/BurstLoop.arm64 build/BurstLoop.x86_64 -output dist/BurstLoop.bundle/Contents/MacOS/BurstLoop
cp Info.plist dist/BurstLoop.bundle/Contents/Info.plist
codesign --force --sign - --timestamp=none dist/BurstLoop.bundle
codesign --verify --strict dist/BurstLoop.bundle
lipo -info dist/BurstLoop.bundle/Contents/MacOS/BurstLoop
