# Changelog

## v0.1.0-preview.1 — 2026-12-06

Initial public collection preview. This collection tag does not reset the individual bundle versions.

- Include BurstLoop, BlockShuffleArea, PersonCopies, PersonCut, PersonCutRVM, CopiesTimecode and ShowRecorder source and tests.
- Build universal macOS binaries from the included source.
- Add English installation, usage, contribution, validation, licensing and limitation documentation.
- Share dependencies under vendor/; preserve their license boundaries and notices.
- Guard the Windows-only FFGL loader include for the macOS source subset.
- Add a repeatable LTC roundtrip test command for CopiesTimecode.

This is not a production-stability declaration. Arena rehearsal, Intel runtime validation and hardware-integration checks remain outstanding. No prior public release history is claimed.
