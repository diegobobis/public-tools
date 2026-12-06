# PersonCutRVM

Local recurrent video matting using the RVM CoreML model. Colour frames are buffered and paired with their own inferred masks. Inference uses letterboxed 1280×720 input, then crops padding from the mask. Results retain the original colour resolution.

**Compute**: Automatic or CPU. **Output**: Person Cutout, Mask or Background Only. **Edge Detail** and **Threshold** shape alpha. **AI FPS** limits request frequency, not achieved fps. **Reset Memory** clears recurrent state on a new press. **Enabled** bypasses the effect. **Status** reports the inference state.

While starting, on error or after a mask becomes stale for one second, cutout/background output becomes transparent. Disable the effect to recover live input. Holding the last matched frame introduces latency and can reduce motion cadence. No performance promise is made.

macOS 12+, universal arm64/x86_64. Output: `dist/PersonCutRVM.bundle`. Portable and precompiled CoreML models are included; the runtime can recompile the portable model if needed.

## License and provenance

Integration source is MIT. The combined package contains GPL-3.0 RVM code and model; preserve `COPYING-GPL-3.0.txt`, model license and corresponding source in `../../vendor/RobustVideoMatting`. See the root THIRD_PARTY_NOTICES. No client images are included. `tests/real_model.mm` is an optional harness requiring a separately supplied image; it is not run by the default test script.

## Build and test

From this directory, run `bash build.sh`, then `bash test.sh`. Build from the complete repository so that `../../vendor` is available. See the [validation report](../../docs/VALIDATION.md) for observed results.

Installation: [repository guide](../../docs/INSTALLATION.md). Rehearse in Arena before a show.
