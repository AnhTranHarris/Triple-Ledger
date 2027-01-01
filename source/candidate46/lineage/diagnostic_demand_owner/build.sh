#!/usr/bin/env bash
set -euo pipefail
here="$(cd "$(dirname "$0")" && pwd)"
lineage="$(dirname "$here")"
bundle="$(dirname "$lineage")"
runtime="$(realpath "${1:?protected inherited runtime}")"
stage="${2:?fresh isolated stage}"
test ! -e "$stage"
bash "$lineage/native_late_source/build.sh"
(cd "$lineage/native_source_graph"; g++ -O3 -ffp-contract=off -std=c++17 -shared -fPIC graph.cpp v18_memory_bounded.cpp v18_finite.cpp -o source_graph.next.so; mv source_graph.next.so source_graph.so)
python "$lineage/single_execution_owner/build_owner.py"
python "$lineage/chronological_delivery/build.py" "$stage" --runtime "$runtime"
cp "$stage/engine_aovl_native_retention.so" "$bundle/candidate/engine_aovl_historical_independence.so"
python "$here/seal.py"
