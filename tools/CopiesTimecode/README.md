# CopiesTimecode

A small standalone LTC-to-OSC demonstration for PersonCopies. Requires macOS 12+. Output: `dist/Copies Timecode.app`.

The fixed destination is `127.0.0.1:7000` and the fixed OSC address is `/composition/layers/2/clips/21/video/effects/personcopies/effect/copies`. Cues at 30 fps: 0 copies before 10 seconds, 2 from 10 to 20 seconds, 4 from 20 to 30 seconds, then 0. Float values are 0, 0.2 and 0.4. This version does not provide configurable routing or cue lists.

Enable Arena OSC Input on port 7000 and prepare that exact clip/effect. The Spanish UI offers a 35-second simulation, audio-input selection and an explicit send-enable control. Use forward 30 fps non-drop-frame LTC on channel 1. Loss of valid LTC for 0.5 seconds, normal stop or disabling send resets Copies to zero. A crash or force-quit can leave the last value in Arena. UDP does not confirm delivery.

Build: `bash build.sh`. Test: `bash test.sh`. Build includes a cue/packet self-test without starting the app UI or sending production OSC. Dependencies: dynamic libltc, with source and LGPL notices under `../../vendor/libltc`. See the root license notes for replacement and rebuilding.
