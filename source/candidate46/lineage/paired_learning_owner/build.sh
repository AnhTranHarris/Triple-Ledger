#!/usr/bin/env bash
set -euo pipefail
d="$(cd "$(dirname "$0")" && pwd)"
b="$(cd "$d/../.." && pwd)"
r="$(realpath "${1:?protected runtime}")"
stage="$(realpath -m "${2:?fresh stage}")"
python "$b/lineage/cooperative_policy_owner/rebuild_execution.py" "$r" "$stage"
cp "$stage/engine_native_trailing.so" "$b/execution/engine_native_trailing_owner.so"
python "$b/lineage/single_execution_owner/build_owner.py"
python "$b/lineage/single_execution_owner/build_owner.py" --training-only
python "$d/seal.py"
