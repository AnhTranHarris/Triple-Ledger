#!/usr/bin/env bash
set -euo pipefail
here="$(cd "$(dirname "$0")" && pwd)"; lineage="$(dirname "$here")"; bundle="$(dirname "$lineage")"
runtime="$(realpath "${1:?protected runtime}")"; pair="${2:?new pair stage}"; source="${3:?new source stage}"
test ! -e "$pair"; test ! -e "$source"
g++ -O3 -std=c++20 -ffp-contract=off -shared -fPIC -Wl,-Bsymbolic "$lineage/shared_sensor_owner/sensors.cpp" -o "$bundle/candidate/v6_geometry_view.so"
g++ -O3 -std=c++17 -ffp-contract=off -shared -fPIC -Wl,-Bsymbolic "$lineage/v11_compact_analog/compact.cpp" -o "$lineage/v11_compact_analog/compact.so"
g++ -O3 -std=c++17 -ffp-contract=off -shared -fPIC -I"$runtime" "$lineage/tl_native_source_routes/source_packet.cpp" -o "$lineage/tl_native_source_routes/source_packet.so"
(cd "$lineage/native_source_graph"; g++ -O3 -ffp-contract=off -std=c++17 -shared -fPIC graph.cpp v18_memory_bounded.cpp v18_finite.cpp -o source_graph.so)
g++ -O3 -std=c++17 -ffp-contract=off -shared -fPIC "$lineage/native_score_graph/owner.cpp" -o "$lineage/native_score_graph/owner.so"
python "$lineage/cooperative_policy_owner/rebuild_execution.py" "$runtime" "$pair"
cp "$pair/engine_native_trailing.so" "$bundle/execution/engine_native_trailing_owner.so"
python "$lineage/single_execution_owner/build_owner.py"
python "$lineage/chronological_delivery/build.py" "$source" --runtime "$runtime"
cp "$source/engine_aovl_native_retention.so" "$bundle/candidate/engine_aovl_historical_independence.so"
python "$lineage/mature_training/install_source.py" "$source"
sed -i 's/g++ -O2 -ffp-contract=off -std=c++17/g++ -O2 -ffp-contract=off -std=c++17 -DTL_MATURE_STREAM/g' "$source/.build_native_retention.sh"
bash "$source/.build_native_retention.sh"
cp "$source/engine_aovl_native_retention.so" "$bundle/training/engine_aovl_mature_training.so"
python "$lineage/single_execution_owner/build_owner.py" --training-only
python "$here/seal.py"
