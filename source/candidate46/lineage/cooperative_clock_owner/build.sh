#!/usr/bin/env bash
# Reproduce the research candidate with the authorized protected runtime.
# Build in a fresh external directory, never under the protected source.
set -euo pipefail
d="$(cd "$(dirname "$0")" && pwd)"
b="$(cd "$d/../.." && pwd)"
r="$(realpath "${1:?protected triple_ledger_cumulative directory}")"
stage="$(realpath -m "${2:?fresh external stage}")"
python "$b/lineage/chronological_delivery/build.py" "$stage" --runtime "$r"
cp "$stage/engine_aovl_native_retention.so" "$b/candidate/engine_aovl_historical_independence.so"
# Exact frozen graph parameters remain unchanged, rebuild executable only.
(cd "$b/lineage/native_source_graph"; g++ -O3 -ffp-contract=off -std=c++17 -shared -fPIC graph.cpp v18_memory_bounded.cpp v18_finite.cpp -o source_graph.so)
python "$b/lineage/single_execution_owner/build_owner.py"
python "$b/lineage/mature_training/install_source.py" "$stage"
sed -i 's/g++ -O2 -ffp-contract=off -std=c++17/g++ -O2 -ffp-contract=off -std=c++17 -DTL_MATURE_STREAM/' "$stage/.build_native_retention.sh"
bash "$stage/.build_native_retention.sh"
cp "$stage/engine_aovl_native_retention.so" "$b/training/engine_aovl_mature_training.so"
python "$b/lineage/single_execution_owner/build_owner.py" --training-only
python "$d/seal.py"
