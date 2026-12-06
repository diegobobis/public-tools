# ShowRecorder

Record OSC controls during a rehearsal and replay them against absolute LTC timecode. Standalone macOS 12+ app with Spanish UI; output: `dist/Show Recorder.app`.

## Set up

Set Arena OSC Input to port 7000 and Output to `127.0.0.1:7001`. Enable output of all relevant OSC messages. Close any other receiver using port 7001. Select the audio interface, provide forward 30 fps non-drop-frame LTC on channel 1 and enable audio input. The test clock can be used without audio LTC.

## Record and replay

1. Prepare initial control states so that the app has received them.
2. Choose **Grabar ensayo…**, select a file and begin after recording is active.
3. Stop and save. The `.oscshow` file contains line-delimited JSON with timecode, OSC addresses and packets, including text values when present.
4. Keep the same composition and effect positions. Use **Abrir grabación…** to load one or more non-overlapping takes, then **Reproducir por LTC**.
5. Use **Parar / Manual** to stop sending. Existing values in Arena are retained.

**Estado** restores persistent control state after a seek. **Acción** sends triggers when crossing their frame, without replaying historical triggers after a seek. **Omitir** records but does not replay a control. Classification is heuristic: review it before a show. Exact-frame actions can fire at a seek destination.

Timecode loss for 0.5 seconds stops and saves recording and suspends playback. A backwards jump or jump greater than 15 frames ends a recording. Takes are selected by absolute timecode range. Maximum 20,000 observed addresses and 480,000 recorded messages per take. UDP delivery is not acknowledged. Recording does not capture audio, video, composition structure or plugin buffers. Only open trusted rehearsal files.

Build: `bash build.sh`. Test: `bash tests/run.sh`. Tests use ephemeral loopback ports, not Arena's production port. The app dynamically links libltc; source and LGPL notices are under `../../vendor/libltc`.
