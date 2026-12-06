# Installation and rehearsal

## FFGL effects

Download a preview package from Releases and verify it against the release's `SHA256SUMS.txt`. Extract it and keep the included licenses. Quit Arena, copy the complete `.bundle` into one of Arena's configured FFGL Plugin Directories, restart, and search for the effect by name. This repository uses FFGL SDK 2.2. Exact host-version validation is recorded separately in VALIDATION.md.

Use a disposable rehearsal composition first. Map the effect parameter through Arena's shortcut editor if MIDI control is needed. A held button requires both press and release events. These plugins do not install themselves or modify an Arena composition.

## Companion applications

Run `Copies Timecode.app` or `Show Recorder.app` separately. For audio input, macOS may request microphone access; that permission also covers audio interfaces. LTC is expected on channel 1 at 30 fps non-drop-frame, moving forwards. Do not route LTC to speakers. The applications do not record audio.

For ShowRecorder, set Arena OSC Input to port 7000 and OSC Output to `127.0.0.1:7001`, then enable the appropriate output-all-messages shortcut preset. Do not run multiple receivers on port 7001. UDP delivery is not acknowledged.

## macOS distribution

The binaries use local ad-hoc signatures, without Developer ID signing or notarization. macOS may block downloaded packages. Review the source and build locally if you cannot establish trust in a download. This project does not ask you to disable system-wide security protections.

## Before a live show

Test the exact Mac, Arena version, camera, audio interface, controller and composition. Check bypass behavior, timecode loss, seek behavior, GPU/memory load and a full-duration rehearsal. Automated tests do not establish frame rate or suitability for a particular performance.
