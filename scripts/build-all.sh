#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
for tool in BurstLoop BlockShuffleArea PersonCopies PersonCut PersonCutRVM CopiesTimecode ShowRecorder; do
  bash "tools/$tool/build.sh"
done
