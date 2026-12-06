#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
APP="$PWD/dist/Show Recorder.app"
mkdir -p "$APP/Contents/MacOS" "$APP/Contents/Frameworks"
clang -O2 -dynamiclib -arch arm64 -arch x86_64 -mmacosx-version-min=12.0 ../../vendor/libltc/src/{ltc,decoder,encoder,timecode}.c -install_name @rpath/libltc.dylib -o "$APP/Contents/Frameworks/libltc.dylib"
clang -O2 -fobjc-arc -arch arm64 -arch x86_64 -mmacosx-version-min=12.0 -I../../vendor/libltc/src src/{main,OSC,Session}.m -L"$APP/Contents/Frameworks" -lltc -Wl,-rpath,@executable_path/../Frameworks -framework Cocoa -framework AVFoundation -framework CoreAudio -framework AudioUnit -framework QuartzCore -o "$APP/Contents/MacOS/ShowRecorder"
cat > "$APP/Contents/Info.plist" <<'PLIST'
<?xml version="1.0" encoding="UTF-8"?><!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd"><plist version="1.0"><dict><key>CFBundleExecutable</key><string>ShowRecorder</string><key>CFBundleIdentifier</key><string>es.diegobobis.ShowRecorder</string><key>CFBundleName</key><string>Show Recorder</string><key>CFBundlePackageType</key><string>APPL</string><key>CFBundleShortVersionString</key><string>1.0</string><key>LSMinimumSystemVersion</key><string>12.0</string><key>NSMicrophoneUsageDescription</key><string>Leer LTC del canal 1 de tu tarjeta. No se graba audio.</string></dict></plist>
PLIST
codesign --force --sign - "$APP/Contents/Frameworks/libltc.dylib"
codesign --force --sign - "$APP"
codesign --verify --deep --strict "$APP"
