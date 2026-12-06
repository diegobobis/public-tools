# BurstLoop

Capture a new burst of incoming frames when **Trigger/Hold** turns on. Once captured, loop it until Hold turns off; Off immediately restores the live input. **Loop Length** selects 1–30 frames, default 3. Changing length during Hold affects the next capture. Resolution changes invalidate the old capture.

macOS 11+, universal arm64/x86_64. Output: `dist/BurstLoop.bundle`. Capture storage is limited to 512 MiB per instance. Failed allocation falls back to live until the next trigger. The effect does not process audio or clip transport.

For example, triggering on frame H with a length of 3 captures H, I, J, then repeats H, I, J. Frames before the trigger are not captured.

## Build and test

From this directory, run `bash build.sh`, then `bash test.sh`. Build from the complete repository so that `../../vendor` is available. See the [validation report](../../docs/VALIDATION.md) for observed results.

Installation: [repository guide](../../docs/INSTALLATION.md). Rehearse in Arena before a show.
