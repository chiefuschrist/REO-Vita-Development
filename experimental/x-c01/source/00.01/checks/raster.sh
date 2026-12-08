#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
set -- ../X-B02/upstream/reference/*Dependency*/PS2Recomp/ps2xRuntime
rt=$1
for mode in scalar lanes; do
  set --
  if [ "$mode" = lanes ]; then set -- -D__ARM_NEON=1; fi
  clang++ -std=c++20 -O2 -ffp-contract=off -include cmath -I../X-B02/00.09/checks/shim -I../X-B02/00.11/src -I../X-B02/00.09/src -I../X-B02/00.09/checks -I"$rt/include" "$@" checks/raster.cpp -o "logs/raster-$mode"
  "logs/raster-$mode" > "logs/raster-$mode.txt"
done
