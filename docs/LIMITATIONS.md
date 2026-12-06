# Known limitations

- macOS only. Intel binaries are compiled, but the current validation machine is Apple Silicon.
- No documented end-to-end test in Arena is claimed by this public preparation pass.
- FFGL rendering tests use Apple Software Renderer; they are correctness tests, not GPU benchmarks.
- Effects use 8-bit textures; do not assume an HDR-preserving processing path.
- BurstLoop captures incoming host-rendered frames, which can include repeated camera frames. Its capture buffer is capped at 512 MiB per instance.
- BlockShuffleArea ships with an area width default of 54%. Set width and height to 100% to affect the whole input. Changes swap blocks abruptly, without animated transitions.
- PersonCopies needs transparency to isolate the subject; it does not detect or cut out people.
- PersonCut applies asynchronous Vision masks to live frames. It can lag motion and passes the original image when no valid mask is available. It is not a privacy filter.
- PersonCutRVM pairs masks with the corresponding buffered frame. This adds latency and can reduce motion cadence; unavailable or stale masks produce transparency. Its inference input is letterboxed to 1280×720. The two colour buffers are capped at 256 MiB, excluding the model and other memory.
- CopiesTimecode has fixed cues and a fixed OSC path for layer 2, clip 21. It is a demonstration utility, not a configurable show controller.
- ShowRecorder classifies OSC addresses heuristically. Review state/action/ignore classifications. It cannot reconstruct arbitrary clip transport when seeking, or reproduce a camera buffer captured during a previous rehearsal.
- ShowRecorder records OSC data, not video, audio, compositions or plugin installations. The current UI is Spanish. Only 30 fps forward non-drop-frame LTC is supported.
- ShowRecorder recordings are intended for trusted local use; parser hardening and broader malformed-file coverage remain future work.
- No production uptime, adoption, download or performance metrics are asserted.
