#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
rt=$(ls -d ../upstream/reference/*Dependency*/PS2Recomp/ps2xRuntime)
for mode in scalar lanes; do
    set --
    if [ "$mode" = lanes ]; then set -- -D__ARM_NEON=1; fi
    clang++ -std=c++20 -O2 -ffp-contract=off -include cmath -Ichecks/shim -I"$rt/include" "$@" checks/sprite_compare.cpp -o "checks/compare-$mode"
    "checks/compare-$mode" >"logs/compare-$mode.txt"
done
