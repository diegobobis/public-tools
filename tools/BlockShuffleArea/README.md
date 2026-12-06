# BlockShuffleArea

Swap two neighbouring blocks at a time inside an adjustable rectangle, preserving the image outside it. Video continues playing inside the blocks.

**Trigger/Hold** enables swaps; Off restores the live layout. **Columns**: 2–8, default 3. **Rows**: 1–8, default 2. **Change Seconds**: 1–30, 60, 120 or 300; **Quietos / Still** holds the layout while the video stays live. Default interval: 30 seconds. **Area Left/Top/Width/Height** use percentages relative to the input image, from its top-left corner. Default width is 54%; set width and height to 100% for the entire input.

Changing area or grid restarts the layout. Changing interval keeps the current layout. Still selected before Hold produces one initial swap. Transitions are immediate swaps, not smooth animation.

macOS 11+, universal arm64/x86_64. Output: `dist/BlockShuffleArea.bundle`.

## Build and test

From this directory, run `bash build.sh`, then `bash test.sh`. Build from the complete repository so that `../../vendor` is available. See the [validation report](../../docs/VALIDATION.md) for observed results.

Installation: [repository guide](../../docs/INSTALLATION.md). Rehearse in Arena before a show.
