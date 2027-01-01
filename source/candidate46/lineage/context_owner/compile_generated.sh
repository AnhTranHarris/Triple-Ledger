#!/usr/bin/env bash
set -euo pipefail
R="$(realpath "${1:?generated private stage}")"; O="$(realpath -m "${2:?output}")"; cd "$R"
P="$PWD/parent"; A="$PWD/addenda/advanced_sources/advisers"
extra=(); if [[ "${3:-}" == --learning-qc ]]; then extra+=(-DTL_PAIR_LEARNING_QC); elif [[ -n "${3:-}" ]]; then exit 2; fi
g++ "${extra[@]}" -O2 -ffp-contract=off -std=c++17 -shared -fPIC -Wl,-Bsymbolic -DHGAOVL_PRETRAINING_TEACHER -DHGAOVL_PRETRAINING_LIFECYCLE -I"$PWD" -I"$P/dual" -I"$P/third_ledger" -I"$P/c43/native_headers" -I"$P/cooperative_learning" -I"$P/route_connection" -I"$P/advanced_sources" -I"$A/native_passage_structural_policy_connection" -I"$A/received_lifecycle_connection_20261210" generated/engine.cpp sequence_received.cpp e07_features.o e07_geometry.o e07_tail.o indicator_range05.o -L"$PWD" -l:transition_received.so -l:v6_geometry.so -l:v6_policy.so -l:v7_geometry.so -l:v7_policy.so -l:v8_scan.so -l:v8_router.so -l:v8_experts.so -l:v9_scan.so -l:v10_scan.so -l:v11_scan.so -Wl,-rpath,'$ORIGIN' -o "$O"
