# Third-party notices and license scope

The root MIT license applies to original project code and documentation. It does not replace third-party licenses or grant rights to the names or trademarks of other projects.

## FFGL SDK 2.2

Source: https://github.com/resolume/ffgl/tree/fda8d4a5904eaf09dd97ac0f95c246bd7f9f9a46

The required core source subset is in `vendor/ffgl/ffgl`. Upstream BSD-style notices remain in each file; a full reproduction appears in every FFGL tool's THIRD_PARTY_NOTICES.md. Local change: guard the Windows-only GL Load header include in FFGL.cpp with FFGL_WINDOWS. Unused GL Load sources and SDK examples are not included. This distribution only builds macOS.

## libltc

Source: https://github.com/x42/libltc/tree/bf84b01097a1789c0296cc5fcfc3bf4608407930

The source subset under `vendor/libltc` is byte-for-byte identical to the corresponding local upstream checkout at that commit. LGPL-3.0-or-later notices remain in the headers. The LGPL text is `vendor/libltc/COPYING`; the accompanying GPL text is `vendor/libltc/COPYING-GPL-3.0.txt`.

CopiesTimecode and ShowRecorder dynamically link `libltc.dylib`. You may modify and replace that library and debug those modifications under its license. Rebuild either app using its build.sh; the script builds the included library source and signs both the replacement library and application ad hoc. No proprietary signing key is needed. The complete app integration and library source used for the build accompany the release in the source archive.

## Robust Video Matting (RVM)

Source: https://github.com/PeterL1n/RobustVideoMatting/tree/53d74c6826735f01f4406b5ca9075eee27bec094

Upstream code, model definitions and training/inference code are in `vendor/RobustVideoMatting`, under GPL-3.0. License copies are retained there and in `tools/PersonCutRVM/COPYING-GPL-3.0.txt`. Upstream documentation retains its original attribution. Demonstration GIFs are omitted; links to those local upstream images will not resolve in this source subset. Upstream claims do not represent this project's adoption or performance.

The portable `tools/PersonCutRVM/models/RVM.mlmodel` matches the upstream release asset `rvm_mobilenetv3_1280x720_s0.375_fp16.mlmodel` from v1.0.0 byte-for-byte, verified on 2026-12-06:
https://github.com/PeterL1n/RobustVideoMatting/releases/download/v1.0.0/rvm_mobilenetv3_1280x720_s0.375_fp16.mlmodel

SHA-256: `b1b60ff93d57ba4c3c0eeedd1d38590ccbd498144d4ddcdaf8624dbe69e901ad`.

The precompiled CoreML representation accompanies the portable model; the integration can compile the portable model at runtime if needed. No model training or novel model authorship is claimed. Original integration code retains MIT permissions; the package containing RVM is distributed under GPL-3.0. Redistribution must preserve the corresponding source and notices. Do not describe the entire PersonCutRVM package as MIT-only.

## Apple frameworks and Resolume

Apple frameworks are system dependencies, not redistributed components. Resolume Arena is a separately obtained host application and is not included. No affiliation or endorsement is implied.
