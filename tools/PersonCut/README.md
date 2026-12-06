# PersonCut

Experimental local person segmentation using Apple Vision. **Quality** selects Fast, Balanced or Detailed. **Output** selects Person Cutout, Mask or Background Only. **Softness** and **Threshold** shape the alpha. **AI FPS** limits request frequency (5, 10, 15 or 30); it does not guarantee achieved frame rate. **Status** reports progress or errors.

Inference runs asynchronously on input reduced to a maximum dimension of 512 pixels. The latest mask is applied to the live image, which can produce motion misalignment. With no valid mask, cutout/background output passes the original image through. A mask expires after one second. This is not a privacy filter.

macOS 12+, universal arm64/x86_64. Output: `dist/PersonCut.bundle`. No external model download is required. Vision is an Apple system framework and is not included in this repository.

## Build and test

From this directory, run `bash build.sh`, then `bash test.sh`. Build from the complete repository so that `../../vendor` is available. See the [validation report](../../docs/VALIDATION.md) for observed results.

Installation: [repository guide](../../docs/INSTALLATION.md). Rehearse in Arena before a show.
