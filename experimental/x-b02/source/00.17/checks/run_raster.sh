#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
set -- ../upstream/reference/*Dependency*/PS2Recomp/ps2xRuntime
rt=$1
for mode in scalar lanes; do
    set --
    if [ "$mode" = lanes ]; then set -- -D__ARM_NEON=1; fi
    clang++ -std=c++20 -O2 -ffp-contract=off -include cmath -I../00.09/checks/shim \
        -I../00.11/src -I../00.09/src -I../00.09/checks -I"$rt/include" "$@" checks/raster.cpp -o "checks/raster-$mode"
    "checks/raster-$mode" >"logs/replay-$mode.txt"
done
