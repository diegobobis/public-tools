#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
build_dir="${BLOCKSHUFFLE_BUILD_DIR:-build}"
mkdir -p "$build_dir" dist
sdk="$(xcrun --sdk macosx --show-sdk-path)"
for name in BlockShuffleArea; do
  for arch in arm64 x86_64; do
    xcrun clang++ -std=c++17 -O2 -DNDEBUG -DGL_SILENCE_DEPRECATION \
      -arch "$arch" -mmacosx-version-min=11.0 -isysroot "$sdk" -I../../vendor/ffgl \
      -bundle -Wl,-exported_symbol,_plugMain -framework OpenGL \
      src/BlockShuffle.cpp src/FFGLCore.cpp -o "$build_dir/$name.$arch"
  done
  bundle="dist/$name.bundle"
  mkdir -p "$bundle/Contents/MacOS"
  xcrun lipo -create "$build_dir/$name.arm64" "$build_dir/$name.x86_64" -output "$bundle/Contents/MacOS/$name"
  cat > "$bundle/Contents/Info.plist" <<PLIST
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0"><dict>
<key>CFBundleExecutable</key><string>$name</string>
<key>CFBundleIdentifier</key><string>local.diegobobis.ffgl.$name</string>
<key>CFBundleName</key><string>$name</string>
<key>CFBundlePackageType</key><string>BNDL</string>
<key>CFBundleShortVersionString</key><string>2.1.0</string>
<key>CFBundleVersion</key><string>3</string>
</dict></plist>
PLIST
  codesign --force --sign - --timestamp=none "$bundle"
  codesign --verify --strict "$bundle"
  lipo -info "$bundle/Contents/MacOS/$name"
done
