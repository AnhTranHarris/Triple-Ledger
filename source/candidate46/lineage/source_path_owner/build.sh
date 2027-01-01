#!/usr/bin/env bash
# Rebuild solely in a private stage; no protected source modifications.
set -euo pipefail
d="$(cd "$(dirname "$0")" && pwd)"
b="$(cd "$d/../.." && pwd)"
r="$(realpath "${1:?protected triple_ledger_cumulative directory}")"
stage="$(realpath -m "${2:?fresh external stage}")"
g++ -O3 -std=c++20 -ffp-contract=off -shared -fPIC "$b/lineage/resident_inference/bank.cpp" -ldl -o "$b/lineage/resident_inference/bank.so"
g++ -O3 -std=c++17 -ffp-contract=off -shared -fPIC "$b/lineage/native_r5_owner/owner.cpp" -o "$b/lineage/native_r5_owner/r5_kernel.so"
python "$b/lineage/chronological_delivery/build.py" "$stage" --runtime "$r"
cp "$stage/engine_aovl_native_retention.so" "$b/candidate/engine_aovl_historical_independence.so"
python "$b/lineage/mature_training/install_source.py" "$stage"
sed -i 's/g++ -O2 -ffp-contract=off -std=c++17/g++ -O2 -ffp-contract=off -std=c++17 -DTL_MATURE_STREAM/' "$stage/.build_native_retention.sh"
bash "$stage/.build_native_retention.sh"
cp "$stage/engine_aovl_native_retention.so" "$b/training/engine_aovl_mature_training.so"
python "$d/seal.py"
