#!/usr/bin/env bash
set -euo pipefail
source environment.sh
python edge_candidate/lineage/mature_training/install_source.py "$PWD/edge_stage"
sed -i 's/g++ -O2 -ffp-contract=off -std=c++17/g++ -O2 -ffp-contract=off -std=c++17 -DTL_MATURE_STREAM/g' edge_stage/.build_native_retention.sh
bash edge_stage/.build_native_retention.sh
cp edge_stage/engine_aovl_native_retention.so edge_candidate/training/engine_aovl_mature_training.so
python edge_candidate/lineage/edge_reuse_owner/seal.py
python monitor_replay.py edgestress python edge_candidate/restore_and_run.py --runtime "$R" --tape "$TAPE" --work "$PWD/edgestress" --n 90000 --tag edgestress --operational-witness --research-stress-capital-cents 95000
python candidate/lineage/diagnostic_demand_owner/compare_operational.py priorstress priorstress edgestress edgestress >compare_edgestress.json
python monitor_replay.py edgetrain python edge_candidate/restore_and_run.py --runtime "$R" --tape "$TAPE" --work "$PWD/edgetrain" --n 90000 --tag edgetrain --operational-witness --training-stream
python candidate/lineage/diagnostic_demand_owner/compare_operational.py priortrain priortrain edgetrain edgetrain >compare_edgetrain.json
