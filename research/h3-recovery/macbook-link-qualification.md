# H3-PQ2 MacBook SDK and native link qualification

Date: 2026-12-08 (conversation date). Issue #5, draft PR #8. Evidence parent: `5a8d73d2ea689cfbe8548e2ebadee2d39d907e3b`. Source: owner-supplied terminal output reviewed in ChatGPT; not an independently executed or remotely inspected Mac build. This is new evidence, not part of the original transcript recovery. See [PQ2](../h3-pq2.md) and [recovery guide](README.md).

## Identified candidate reference SDK

Intel macOS 26.7.3 (25G342), x86_64; target arm-vita-eabi; GCC/G++ 15.2.0, GNU ld 2.46.1, CMake 4.5.1, Python 3.15.2, Git 2.50.1 (Apple Git-155). SDK path represented as $VITASDK. Core package vitasdk-core 2026.08.1-1, x86_64-apple-darwin; VDPM 0.1.3-1. Channel 2026.08, core release sdk-snapshot-20260825.611.1, packages release packages-2026.08-snapshot-20261118.73.1, sequence 2026111891. Core repository vitasdk/autobuilds; packages repository vitasdk/vitasdk-autobuild. SDK build timestamp 2026-08-25 12:49:54 (timezone unspecified). Installation log: VDPM installed 2026-12-05 09:50:49 +0900; core installed 09:50:52 +0900.

| Component | Reported revision |
| --- | --- |
| newlib | 64aa7aa33d4f380451a1f100d19589226cdad334 |
| pthread-embedded | 11d2e5722d98c86f33c908fc47b2cf6e55205db5 |
| samples | fe8fbef570f3280586c0c20157146e3faefb2181 |
| vita-headers | ebc8f4f7ac8313fe4f74ca95724116b224bad184 |
| vita-toolchain | c527abce028df33f5281e9ed4994c25fcef53c7d |

The installed headers and toolchain differ from the original H3 research reference revisions. Keep the identified release as candidate reference; no upgrade, alternative SDK performance comparison or cross-host qualification has been performed.

## Local package integrity

| Object | SHA-256 | Observation |
| --- | --- | --- |
| x86_64-apple-darwin.db | 6964cdbe8b21ac76c2b209b912ab5bf8b80cf61e9f9852c7f6dc72cd4b4edb21 | matches local channel manifest |
| vitasdk-core-2026.08.1-1-x86_64-apple-darwin.pkg.tar.xz | bd5ab1b8e0418c1a7d609597830bdc0327d1232f8ca24967f3638dcabe5ca84d | matches package database |
| x86_64-linux-gnu.db | 09616445bdf8f33ec3452275dccf5191bdc259a4b4c47ccbd9ca2a6f5f61bcae | manifest value only; Linux database not checked |

Database metadata: compressed 46197508 bytes, installed 350937088 bytes, build epoch 1787655860, dependency vdpm>=0.1.3-1. Owner ran shasum -a 256 on cached archive and database, read channel.json and pacman.log, extracted package desc via tar -xOf. Python tarfile extraction to memory and SHA-256 comparisons of archive members against installed files passed 10/10. Nine individually reported fingerprints below; version_info.txt passed comparison but its digest was not printed.

| Selected file relative to SDK | SHA-256 |
| --- | --- |
| arm-vita-eabi/include/psp2/gxm.h | 80b0b9dce238b8570fdd964e04d3c276d0f62e0ba293033c01c5a299ee0d296b |
| arm-vita-eabi/lib/libSceGxm_stub.a | 599bb9529e9dbac92fd6c647921732a74008d7714589a3698b219d8dd669cfab |
| bin/vita-elf-create | 32c83b7b7ec80d3c649a400614c8be28f98fec1306dce394adb9b1f158e593db |
| bin/vita-make-fself | 7ef190f10c22a212f4f94df992ddfd2a8d393e6dea7b1b90f9023bb5a6152a18 |
| bin/arm-vita-eabi-g++ | 6e5de1e7bcee0e8d58f22e6d43a274dc04c821c2b81e36d1a776ab7a06d58646 |
| bin/arm-vita-eabi-gcc | 021de10a2a836f82d4e241db026851f6f7a788c738f7fa4ef8043aeb57cf0e4c |
| bin/vita-pack-vpk | c126866b17e61e82751ee4d68bd9cb629792248e31e95be7e8beabc5c01f62a4 |
| share/vita.cmake | e36388ced2be4d63beff15c6ce3364e5f53fe19efaeb2240a6ad07bd95f1b4f6 |
| share/vita.toolchain.cmake | 0034797aa8e500fb2ed196467081903ff0436065d6d01f78f0f9f0cf03b95692 |

Local consistency only: independent manifest authentication and whole-install integrity not established.

## Historical association

P0.6D, P0.7A and P0.7B CMake caches record Release, identical SDK/compiler/toolchain paths, GNU C++ 15.2.0 and CMake 4.5.1. P0.6D VPK timestamp 2026-12-05 09:54:39 +0900; P0.7A VPK timestamp 10:10:44 +0900, shortly after SDK installation. P0.7B search found no matching retained artifacts in its build directory. Strong circumstantial association for P0.6D/P0.7A; exact historical toolchain binding and matching these specific VPKs to physical logs remain open.

| Owner-local artifact | SHA-256 |
| --- | --- |
| REO-P06D-Smoke.vpk | 7c56ec5c80ddf2165998c914e4c0c28a4185a0bd721d26a54048075ba1c082fb |
| reo_state_smoke.velf | d9c6e2f0543abfe4ea652e931b5fd5cfc83bd6117d627cf7abe22c488e5defa0 |
| P0.6D eboot.bin | 7d3fda5fb367b820bbc569f659358cc02126670fb3975a84dcb9248df2d4a15d |
| REO-P07A-CPU.vpk | 838159643837f5b9335fb1ebac780856e43b63fc7655b31c978f715be3fbfb1b |
| reo_cpu_probe.velf | a82b8fb4631d473510bcdb1aaec5c618a941422d17a95691c4524f24277607a5 |
| P0.7A eboot.bin | cd4e5c91461dfecdad366be7863af124225b68eadc288b74b662541c6eb60e14 |

## Native build qualification: PASS (owner-reported)

Shader-free PQ2 probe, no GXM calls executed, no device installation. Actual source (source digest below):

```c
#include <psp2/gxm.h>

static void (*volatile finish_ref)(SceGxmContext *) = sceGxmFinish;
static int (*volatile size_ref)(
    const SceGxmRenderTargetParams *,
    unsigned int *
) = sceGxmGetRenderTargetMemSize;

int main(void)
{
    return finish_ref == 0 || size_ref == 0;
}
```

Path-neutral reproduction, starting with probe.c in a fresh temporary workspace; actual commands used the same flags and separate run directories:

```bash
set -eu
work="$PWD"
for run in 1 2; do
    out="$work/run-$run"
    mkdir -p "$out"
    "$VITASDK/bin/arm-vita-eabi-gcc" -Wall -Wextra -Werror -O2 \
        "$work/probe.c" -Wl,-Map,"$out/probe.map" \
        -lSceGxm_stub -o "$out/probe.elf"
    "$VITASDK/bin/arm-vita-eabi-readelf" -hA "$out/probe.elf"
    grep -E 'sceGxmFinish|sceGxmGetRenderTargetMemSize' "$out/probe.map"
    "$VITASDK/bin/vita-elf-create" "$out/probe.elf" "$out/probe.velf"
    shasum -a 256 "$out/probe.elf" "$out/probe.velf"
done
cmp "$work/run-1/probe.elf" "$work/run-2/probe.elf"
cmp "$work/run-1/probe.velf" "$work/run-2/probe.velf"
```

Both builds compiled and linked with strict warnings, both required GXM stubs resolved in each map, both VELF conversions completed, both artifact pairs compared identical. ELF32 little-endian ARM executable, EABI5 hard-float (flags 0x5000400), ARMv7-A, Thumb-2, VFPv3, NEONv1, VFP register arguments, 8-byte ABI alignment, small enums. Entry 0x8100016d. Map addresses sceGxmFinish 0x810032c0, sceGxmGetRenderTargetMemSize 0x810032d0 in both runs. Maps differ; temporary object names differ in reported output, but complete map diff was not examined.

| Preserved artifact | SHA-256 |
| --- | --- |
| probe.c | 7c22a2733930d9dbd2041ebec98608b8a46ecd925230b43f01cccf31f109acaf |
| run-1/probe.elf and run-2/probe.elf | 122f559a6fe969a6e8d43bb0ba6a4aec867c4bf74e000856afb6d4a02be198da |
| run-1/probe.velf and run-2/probe.velf | 6b96a2d1cd4ef6c0ac0762917b67dbd105ad62fa82e8fdbd479f94267391399d |
| run-1/probe.map | 3ab814410710f9d4b8ccb13c4e6752d3fb63ee52c836839fe1c946157d018199 |
| run-2/probe.map | 5378086a31833d6f8d4452edfa4801c5973ec7b3bb3d4994b614db5ebe949e64 |

Owner copied all seven files outside temporary storage into Documents/REO-Vita-Evidence/H3-PQ2-MacBook-Link and reprinted hashes; ELF/VELF matched original reported output. No raw binaries, maps, SDK archives or personal absolute paths included in Git. No VPK created for this probe.

## Open gates and next action

Native compile/link/conversion and same-host repeatability passed for this narrow probe. This supersedes the pending native link status in the historical PQ2 report for the identified Mac SDK only. No physical Vita runtime symbol resolution, GXM initialization, drawing, completion, mapped visibility, shader provenance, integrated runtime or gameplay tested. No H3/H4 gate is closed. Cross-host comparison should pin the same snapshot and compare target-side files, ABI and probe output; host executable hashes may legitimately differ. Preserve Mac baseline unchanged. Resolve shader provenance before native draw implementation; qualify Linux environments separately. Stock 00.17 physical characterization also remains open. No additional Codex task or SDK modification used for the owner-reported checks.
