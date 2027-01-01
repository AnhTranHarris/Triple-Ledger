#!/usr/bin/env bash
set -euo pipefail
here="$(cd "$(dirname "$0")" && pwd)";lineage="$(dirname "$here")";bundle="$(dirname "$lineage")"
runtime="$(realpath "${1:?protected runtime}")";stage="${2:?fresh stage}"
test ! -e "$stage"
python "$lineage/chronological_delivery/build.py" "$stage" --runtime "$runtime"
cp "$stage/engine_aovl_native_retention.so" "$bundle/candidate/engine_aovl_historical_independence.so"
python "$here/seal.py"
if [[ "${3:-}" = training ]]; then
 python "$lineage/mature_training/install_source.py" "$stage"
 sed -i 's/g++ -O2 -ffp-contract=off -std=c++17/g++ -O2 -ffp-contract=off -std=c++17 -DTL_MATURE_STREAM/g' "$stage/.build_native_retention.sh"
 bash "$stage/.build_native_retention.sh"
 cp "$stage/engine_aovl_native_retention.so" "$bundle/training/engine_aovl_mature_training.so"
 python "$here/seal.py"
fi
