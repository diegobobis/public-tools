#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
build_dir="${PERSONCUT_BUILD_DIR:-build}"
mkdir -p "$build_dir" dist/PersonCut.bundle/Contents/MacOS
for arch in arm64 x86_64; do
 xcrun clang++ -std=c++17 -O2 -DNDEBUG -DGL_SILENCE_DEPRECATION -arch "$arch" -mmacosx-version-min=12.0 -I../../vendor/ffgl -c src/PersonCut.cpp -o "$build_dir/PersonCut.$arch.o"
 xcrun clang++ -std=c++17 -O2 -DNDEBUG -DGL_SILENCE_DEPRECATION -arch "$arch" -mmacosx-version-min=12.0 -I../../vendor/ffgl -c src/FFGLCore.cpp -o "$build_dir/Core.$arch.o"
 xcrun clang++ -std=c++17 -O2 -fobjc-arc -arch "$arch" -mmacosx-version-min=12.0 -c src/Segmentation.mm -o "$build_dir/Segmentation.$arch.o"
 xcrun clang++ -arch "$arch" -mmacosx-version-min=12.0 -bundle -Wl,-exported_symbol,_plugMain "$build_dir/PersonCut.$arch.o" "$build_dir/Core.$arch.o" "$build_dir/Segmentation.$arch.o" -framework OpenGL -framework Vision -framework Foundation -framework CoreVideo -framework ImageIO -o "$build_dir/PersonCut.$arch"
done
xcrun lipo -create "$build_dir/PersonCut.arm64" "$build_dir/PersonCut.x86_64" -output dist/PersonCut.bundle/Contents/MacOS/PersonCut
cat > dist/PersonCut.bundle/Contents/Info.plist <<'PLIST'
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0"><dict><key>CFBundleExecutable</key><string>PersonCut</string><key>CFBundleIdentifier</key><string>local.diegobobis.ffgl.PersonCut</string><key>CFBundleName</key><string>PersonCut</string><key>CFBundlePackageType</key><string>BNDL</string><key>CFBundleShortVersionString</key><string>0.1.0</string><key>CFBundleVersion</key><string>1</string><key>LSMinimumSystemVersion</key><string>12.0</string></dict></plist>
PLIST
codesign --force --sign - --timestamp=none dist/PersonCut.bundle
codesign --verify --strict dist/PersonCut.bundle
lipo -info dist/PersonCut.bundle/Contents/MacOS/PersonCut
