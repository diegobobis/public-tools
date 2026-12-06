#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
for tool in BurstLoop BlockShuffleArea PersonCopies PersonCut PersonCutRVM CopiesTimecode; do
  bash "tools/$tool/test.sh"
done
bash tools/ShowRecorder/tests/run.sh
