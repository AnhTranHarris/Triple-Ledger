#!/usr/bin/env bash
# Rebuild only the altered source/graph owners; the approved paired execution
# owner is byte-pinned and intentionally not rebuilt.
set -euo pipefail
d="$(cd "$(dirname "$0")" && pwd)"
b="$(cd "$d/../.." && pwd)"
r="$(realpath "${1:?protected cumulative runtime}")"
stage="$(realpath -m "${2:?fresh external stage}")"
python "$b/lineage/chronological_delivery/build.py" "$stage" --runtime "$r"
cp "$stage/engine_aovl_native_retention.so" "$b/candidate/engine_aovl_historical_independence.so"
python "$b/lineage/mature_training/install_source.py" "$stage"
sed -i 's/g++ -O2 -ffp-contract=off -std=c++17/g++ -O2 -DTL_MATURE_STREAM -ffp-contract=off -std=c++17/' "$stage/.build_native_retention.sh"
bash "$stage/.build_native_retention.sh"
cp "$stage/engine_aovl_native_retention.so" "$b/training/engine_aovl_mature_training.so"
g="$b/lineage/native_source_graph"
g++ -O3 -ffp-contract=off -std=c++17 -shared -fPIC "$g/graph.cpp" "$g/v18_memory_bounded.cpp" "$g/v18_finite.cpp" -o "$g/source_graph.so"
python "$d/seal.py"
