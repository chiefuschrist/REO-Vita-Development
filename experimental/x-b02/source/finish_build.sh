#!/bin/sh
# Run alongside the incremental game build. Package only a completed archive.
set -eu
cd "$(dirname "$0")"
export VITASDK="$(cd ../toolchain/vitasdk && pwd)"
export PATH="$VITASDK/bin:$PATH"
while [ ! -s build/game/libretail_game.a ]; do
    if rg -q 'Traceback' logs/game.txt; then exit 1; fi
    sleep 15
done
# ar writes the archive in place. Wait for its symbol index and final member.
while ! arm-vita-eabi-ar t build/game/libretail_game.a 2>/dev/null | tail -1 | rg -q '^reo_vu_whole_registered_generated.cpp.o$'; do sleep 5; done
cmake --build build/arm -j2
unzip -t build/arm/REO-X-B02.vpk
shasum -a 256 build/arm/REO-X-B02.vpk
