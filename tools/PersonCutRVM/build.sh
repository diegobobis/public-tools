#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
build_dir="${PERSONCUT_BUILD_DIR:-build}"
mkdir -p "$build_dir" dist/PersonCutRVM.bundle/Contents/MacOS
for arch in arm64 x86_64; do
 xcrun clang++ -std=c++17 -O2 -DNDEBUG -DGL_SILENCE_DEPRECATION -arch "$arch" -mmacosx-version-min=12.0 -I../../vendor/ffgl -c src/PersonCut.cpp -o "$build_dir/PersonCut.$arch.o"
 xcrun clang++ -std=c++17 -O2 -DNDEBUG -DGL_SILENCE_DEPRECATION -arch "$arch" -mmacosx-version-min=12.0 -I../../vendor/ffgl -c src/FFGLCore.cpp -o "$build_dir/Core.$arch.o"
 xcrun clang++ -std=c++17 -O2 -fobjc-arc -arch "$arch" -mmacosx-version-min=12.0 -c src/Segmentation.mm -o "$build_dir/Segmentation.$arch.o"
 xcrun clang++ -arch "$arch" -mmacosx-version-min=12.0 -bundle -Wl,-exported_symbol,_plugMain "$build_dir/PersonCut.$arch.o" "$build_dir/Core.$arch.o" "$build_dir/Segmentation.$arch.o" -framework OpenGL -framework CoreML -framework Foundation -framework CoreVideo -framework ImageIO -o "$build_dir/PersonCut.$arch"
done
xcrun lipo -create "$build_dir/PersonCut.arm64" "$build_dir/PersonCut.x86_64" -output dist/PersonCutRVM.bundle/Contents/MacOS/PersonCutRVM
cat > dist/PersonCutRVM.bundle/Contents/Info.plist <<'PLIST'
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0"><dict><key>CFBundleExecutable</key><string>PersonCutRVM</string><key>CFBundleIdentifier</key><string>local.diegobobis.ffgl.PersonCutRVM</string><key>CFBundleName</key><string>PersonCutRVM</string><key>CFBundlePackageType</key><string>BNDL</string><key>CFBundleShortVersionString</key><string>1.0.0</string><key>CFBundleVersion</key><string>1</string><key>LSMinimumSystemVersion</key><string>12.0</string></dict></plist>
PLIST
mkdir -p dist/PersonCutRVM.bundle/Contents/Resources
cp -R models/RVM.mlmodelc models/RVM.mlmodel models/LICENSE-GPL-3.0.txt dist/PersonCutRVM.bundle/Contents/Resources/
codesign --force --sign - --timestamp=none dist/PersonCutRVM.bundle
codesign --verify --strict dist/PersonCutRVM.bundle
lipo -info dist/PersonCutRVM.bundle/Contents/MacOS/PersonCutRVM
