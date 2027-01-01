#!/bin/bash
set -euo pipefail
[[ $# == 4 ]] || { echo 'usage: run_verified_recovery46.sh RUNTIME TAPE PYTHON FRESH_OUT'; exit 2; }
root=$(realpath "$1"); tape=$(realpath "$2"); python=$(cd "$(dirname "$3")" && pwd)/$(basename "$3"); out="$4"; [[ ! -e "$out" ]]; mkdir -p "$out"; out=$(realpath "$out")
here=$(cd "$(dirname "$0")" && pwd); bundle="$here/candidate46"
[[ $(sha256sum "$tape" | cut -d' ' -f1) == d18913515b1465068e73bbb46d16d6e36b0bb36bc69d19dc1290d827ed214c12 ]]
export OPENBLAS_NUM_THREADS=1 OMP_NUM_THREADS=1 TL_ENTRY_ARBITRATION_AUDIT=1 TL_QC_ACTUAL_CAPTURE=1 TL_REPLAY_WARMUP_QUOTES=606 TL_ASSESSMENT_END_QUOTE=20606 TL_BUY_CONTRACT_AUDIT=1 TL_WF_TRACE=1
export TL_LN_MODEL_ROOT="$root/original_ln"
for chunk in 4096 317; do
  name="restore46chunk${chunk}"
  export TL_MP_RECIPIENT_TRACE="$out/${name}_entry.bin" TL_STOP_CAPTURE="$out/${name}.stop.bin"
  "$python" "$bundle/restore_and_run.py" --runtime "$root" --tape "$tape" --work "$out/${name}_run" --offset 3897868 --n 20838 --chunk "$chunk" --tag "$name" --training-stream --operational-replay --joint-capital-cents 10000000 --joint-qc-only > "$out/${name}.log" 2>&1
  echo "Replay $chunk finished; compare receipts against included verified evidence."
done
