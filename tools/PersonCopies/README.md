# PersonCopies

Add symmetric horizontal copies behind the original subject. The input must already have an alpha channel, for example from a keyed camera or a matting effect. This effect does not remove a background.

**Copies** controls up to ten additional copies, arranged in pairs. **Spacing** controls their horizontal distance. **Copy Opacity** affects copies only. **Enabled** bypasses the effect when off. The original remains in front using premultiplied-alpha compositing. Copies outside the image are clipped.

macOS 11+, universal arm64/x86_64. Output: `dist/PersonCopies.bundle`.

## Build and test

From this directory, run `bash build.sh`, then `bash test.sh`. Build from the complete repository so that `../../vendor` is available. See the [validation report](../../docs/VALIDATION.md) for observed results.

Installation: [repository guide](../../docs/INSTALLATION.md). Rehearse in Arena before a show.
