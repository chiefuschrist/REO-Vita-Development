#!/bin/sh
set -eu
cd "$(dirname "$0")"
export VITASDK="$(cd ../toolchain/vitasdk && pwd)"
export PATH="$VITASDK/bin:$PATH"
cmake -S build/retail-runtime-p08b-source -B build/arm -DCMAKE_TOOLCHAIN_FILE="$VITASDK/share/vita.toolchain.cmake" -DCMAKE_BUILD_TYPE=Release
cmake --build build/arm -j2 --target reo_handwritten reo_core
python3.15 -B build_game.py
cmake --build build/arm -j2
shasum -a 256 build/arm/REO-X-B02.vpk
