# Validation — 2026-12-06

Environment: macOS 26.6.2, arm64, Apple clang 21.0.0. Build scripts produced x86_64 + arm64 binaries for all seven tools. FFGL host tests ran on arm64 with Apple Software Renderer. Tests use synthetic inputs; no client compositions or private camera images were published.

| Tool | Observed result |
| --- | --- |
| BurstLoop | Build passed; 140 frames checked, including looping, release, retrigger, resize, alpha, crop, viewport and GL state |
| BlockShuffleArea | Build passed; 71 frames checked, including region isolation, intervals, Still/resume, seeking and GL state |
| PersonCopies | Build passed; 75 frames checked, including copy count, opacity, clipping, bypass and GL state |
| PersonCut | Build passed; actual-bundle loading/passthrough tests and synthetic-mask tests passed |
| PersonCutRVM | Build passed; actual model-inference host test and synthetic-mask tests passed |
| CopiesTimecode | Build and cue/OSC packet self-test passed; LTC roundtrip passed at 44.1, 48 and 96 kHz, decoding 1,059 frames at each rate |
| ShowRecorder | Build passed; OSC parsing, nested bundles, seeks, dropout, echo suppression, loopback record/playback and file recovery tests passed |

Run `bash scripts/build-all.sh` and `bash scripts/test-all.sh` to repeat these checks. Per-tool test output is retained in docs/test-results/. Output from build intermediates is not shipped.

## Limits and warnings

Arena itself, an Intel Mac, live MIDI hardware, a physical LTC signal/audio interface and a full show rehearsal were not exercised in this preparation pass. No GPU performance or segmentation-accuracy benchmark was run. PersonCut's actual-bundle test does not establish real-person mask quality. PersonCutRVM's inference test does not establish quality under stage lighting.

ShowRecorder builds emit warnings for deprecated macOS file-dialog APIs. CoreML emitted environment diagnostics during the RVM test, but the test completed successfully. The first ShowRecorder test attempt was blocked by local socket permissions; it passed when local networking was allowed.

## Publication review

Original source license headers name Diego Bobis; the owner confirmed these are his projects for publication. Dependency licenses and provenance are documented separately. The portable RVM model was byte-compared with the official release asset. Existing local timestamps and historical TEST_RESULTS files were not used as new test results.

The publication file set was searched for private-key headers, common GitHub/OpenAI/AWS/Slack tokens, credential assignments, credential URLs, private user-directory paths and sensitive filenames. No matches were found. This is a bounded pattern-based check plus a review of build scripts, native source and dependencies, not an independent security audit or proof that defects are absent. Existing Git history, local caches, client media and installed application folders are not part of this initial publication.
