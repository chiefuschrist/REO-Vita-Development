# H3-PQ2 qualification and proposed H3 specification amendment

2026-12-07 · Codex · issue #5 · branch `research/5-h3-native-gpu` · base `b0e3db1a5210b3939ef9d9cd9fa4963a68f906cd`. This addendum proposes corrections to the [original research](h3-native-gpu.md). The engineering decision concerns the standalone diagnostic only.

## SDK identity and reproducibility — UNVERIFIED

I searched all 18 locally reachable commits, including the 16 converted historical commits, for SDK versions, archive labels, compiler identifiers, toolchain files and package manifests. I reviewed the build targets, CI workflow, research index, provenance and publication records, migration checksums, project status, H2 evidence index, and the available GitHub issue/PR records in both repositories. Historical PR #1 records a Mac rebuild, VitaSDK link and package verification. C++ Threads 00.09 and GS Worker 00.11 are diagnostic versions. Their CMake files select the installed SDK via the environment. The migration hashes identify archives and diagnostic evidence. None of the inspected records binds a specific SDK artifact to a validated VPK. The migration PR's cutover record explicitly limits its mapping to shared Git history. [Original PR #1](https://github.com/chiefuschrist/REO-Vita/pull/1) · [Evidence index](../EVIDENCE-SUMMARIES.md) · [Migration hashes](../migration/SHA256SUMS) · [Cutover record](https://github.com/chiefuschrist/REO-Vita-Development/blob/0ebf5c2d1a5ff3b235056563136bf34c5e027dca/migration/SHA1-CUTOVER.md)

**SDK decision.** Prefer the historical target toolchain if its identity and matching Linux distribution can be established. A Mac executable digest identifies the Mac tool only. For Linux cloud reproduction, match release/build manifest, target GCC/binutils/newlib, ABI variant, header and stub revisions, packaging tools and actual target-file hashes. Compare outputs of a controlled Linux rebuild with the recorded reference. Different packaging timestamps require investigation before a bit-reproduction claim. If recovery fails, qualify an explicitly selected new baseline separately. PQ1's **2026.08.1-1** is an available candidate. Historical equivalence and approval remain open. Current cloud lacks the cross compiler. No SDK installation is required for identity collection.

### Owner recovery on Mac or WSL

Run these commands in Bash on the machine used for the successful build. Use the original build directory and preserved VPK. Replace the three paths with actual local paths. Use the SDK path in that build's CMake cache if it differs from today's environment. Commands only read files and print output. Share sanitized identifiers, versions and hashes. Keep full logs, local paths and archives on the machine.

```bash
build='/actual/path/to/the/successful/native/build'
vpk='/actual/path/to/the/validated.vpk'
sdk='/actual/path/to/the/sdk/used/by/that/build'

uname -sm
grep -E '^(CMAKE_(C|CXX)_COMPILER|CMAKE_TOOLCHAIN_FILE|VITASDK|CMAKE_BUILD_TYPE):' "$build/CMakeCache.txt"
find "$build/CMakeFiles" -name 'CMake*Compiler.cmake' -exec \
  grep -HE '^set\(CMAKE_(C|CXX)_COMPILER(_ID|_VERSION|_TARGET)? ' {} \;
"$sdk/bin/arm-vita-eabi-gcc" -dumpmachine
"$sdk/bin/arm-vita-eabi-gcc" -v 2>&1
"$sdk/bin/arm-vita-eabi-ld" --version | head -1
python3 - "$sdk" "$vpk" <<'PY'
from pathlib import Path
import hashlib, json, subprocess, sys, zipfile
sdk, vpk = map(Path, sys.argv[1:])
def identify(p):
    if p.is_file():
        print(p.name, hashlib.sha256(p.read_bytes()).hexdigest())
    else:
        print(p.name, "unavailable")
for f in ("version_info.txt","share/vita.cmake","share/vita.toolchain.cmake",
          "bin/arm-vita-eabi-gcc","bin/arm-vita-eabi-ld","bin/vita-elf-create",
          "bin/vita-make-fself","bin/vita-pack-vpk","arm-vita-eabi/include/psp2/gxm.h",
          "arm-vita-eabi/lib/libSceGxm_stub.a","arm-vita-eabi/lib/libSceSysmem_stub.a",
          "arm-vita-eabi/lib/libSceIofilemgr_stub.a"):
    identify(sdk / f)
for lib in ("libc.a","libgcc.a","crt0.o"):
    path = subprocess.check_output([str(sdk/"bin/arm-vita-eabi-gcc"),
                                    "-print-file-name="+lib],text=True).strip()
    if Path(path).is_absolute(): identify(Path(path))
    else: print(lib,"unresolved")
version = sdk/"version_info.txt"
if version.is_file(): print(version.read_text(errors="replace"))
manifest = sdk/"var/lib/vdpm/channel.json"
if manifest.is_file():
    d=json.loads(manifest.read_text())
    print("channel", d.get("channel"), "core release", d.get("core",{}).get("release"))
    identify(manifest)
identify(vpk)
if vpk.is_file():
    with zipfile.ZipFile(vpk) as z:
        for name in ("eboot.bin","sce_sys/param.sfo"):
            print(name,hashlib.sha256(z.read(name)).hexdigest())
PY
```

Also hash the original downloaded SDK archive and retained native ELF if present, using `shasum -a 256 "/actual/path/to/file"` on macOS or `sha256sum "/actual/path/to/file"` on WSL. Read the ELF attributes with `"$sdk/bin/arm-vita-eabi-readelf" -Ah "/actual/path/to/native.elf"`. Compare target architecture and floating-point ABI. Verify the historical H2 link evidence independently with the same hash command on `evidence/H2/sdk-link-evidence.txt` (expected SHA-256 `a4ae7c6c30c8077653269603c9817f465789bfef316ccc9984aae08fb1bcb233`). Inspect that file and the matching configure/package log locally for original compiler banner, SDK revision, artifact filename, build date and VPK digest.

**Required outputs.** Report which diagnostic/version and retained VPK/ELF were identified, historical cache/compiler identifiers, target ABI, SDK archive/release or component revisions, and the target-header/stub and packaging-tool hashes available. Distinguish historical log observations from fingerprints of the installation as it exists today. A verified archived installer plus contemporaneous evidence connecting that installation to the successful build can establish identity. A lone VPK hash, today's installation, or GCC's version string leaves the historical binding open. If components differ across hosts, preserve the discrepancy.

## Shader provenance decision — PARTIAL

SDL PR #4161 is the upstream review associated with the raw GXM import. Its description and reviewed discussion did not identify a shader compiler, invocation or compiler-output agreement. The pinned SDL tree contains Cg and GXP arrays but I found no Vita GXM shader-build recipe in its renderer directory. libvita2d's pinned Makefile archives already compiled shader objects. It does not provide a rule to rebuild them from Cg. PQ1 verified the matching shader text and differing GXP payloads. That prevents using the libvita2d binary as evidence for the SDL binary's compiler identity. SDL's zlib notice explicitly grants redistribution of the covered software subject to its conditions. A separate output restriction has neither been established nor ruled in by compiler evidence. Avoid inferring a restriction solely from the binary format. [SDL PR](https://github.com/libsdl-org/SDL/pull/4161) · [Import](https://github.com/libsdl-org/SDL/commit/6ba84975184c39ceef9246a25901193f5692f10b) · [SDL shader header and notice](https://github.com/libsdl-org/SDL/blob/daa2f2dd432ba6f99979e68d7515e95b17af9e11/src/render/vitagxm/SDL_render_vita_gxm_shaders.h) · [libvita2d build rule](https://github.com/xerpi/libvita2d/blob/a8f15ab09d5233f0a4e4ad0e8f6ade0da888cbed/libvita2d/Makefile)

| Alternative | Provenance and reproduction | Compatibility, complexity and maintenance |
| --- | --- | --- |
| Pinned SDL clear pair | Exact byte identity and zlib notice verified. Source-to-GXP recipe and generator terms unresolved. Preserve notice and identify extracted/modified source. | Strong direct GXM precedent and lowest integration cost. Pin pair and verify parameter metadata, alignment, format and device acceptance. |
| libvita2d clear pair | MIT notice and source/objects available. Different GXP bytes and an object-consuming build leave generator questions open. | Direct GXM precedent. Import/extract/maintain another artifact pair. Switching provides little provenance advantage. |
| SDK SDL rectangle sample | CC0 sample code covers the application. Its dependencies supply the shaders and retain their own terms. | Useful packaging/display smoke. SDL's Vita renderer lacks the required public off-screen readback. Adds renderer dependencies. |
| Independently authored clip-position and constant-color shaders, compiled offline | Project can identify source author and source license, pin compiler/version/options, review applicable output terms, retain source and compare two clean outputs. This route still needs a lawfully available compiler with an established output policy. | Small shader interface and predictable long-term maintenance if builds are reproducible. Requires compiler access, ABI inspection, GXP validation and a stock test. |
| Compile on device with vitaShaRK | Public wrapper uses the PSM SceShaccCg module and requires SceShaccCgExt. Wrapper provenance alone does not establish module/output redistribution rights. | Adds runtime setup and lifetime dependencies to a stock diagnostic. Highest operational burden. [Pinned project description](https://github.com/Rinnegatamante/vitaShaRK/blob/df24065e65098b2d1ac533760109ad4367573f28/README.md) |

**Shader decision.** Seek a documented generator/version, flags and applicable output permissions for the exact SDL pair through existing owner records or a maintainer statement. Retain SDL's notice. If that route cannot be established, prefer independently authored minimal source compiled offline with a documented authorized compiler and output terms. Neither unresolved pair is proposed for vendoring. The link probe below can proceed independently of this decision when the historical SDK or a separate qualification SDK is available.

## Proposed amendment to the H3 specification

This section supersedes the original surface dimensions, A/B schedule, memory estimate and teardown procedure upon acceptance. The rest of the original evidence remains historical.

1. **Framebuffer and oracle.** Use 60 × 64 logical pixels, 64 pixels per row, 256 bytes per row, linear ABGR8888, no MSAA or blending, all four channels enabled. Apply viewport `(30,30,32,-32,0.5,0.5)` and clip conversion `(x/30-1,1-y/32)`. Retain the original rectangle, full-screen draw and integer-coordinate mask. Read increasing-address RGBA bytes. Compare 160 foreground and 3,560 background pixels exactly, exclude the 120 boundary pixels and x=60–63 padding. For generation g=0..15 choose background by floor(g/4) from `0000FFFF,00FFFFFF,FF00FFFF,FFFFFFFF` and foreground by g modulo 4 from `FF0000FF,00FF00FF,FFFF00FF,FF000000`. Every ordered pair is unique within a launch. Start with fresh poison and unique log identity each launch. A retired image from any other generation must fail.
2. **Memory.** Track the default 16 MiB driver parameter-buffer request against expected CDRAM use. Count 2,704 KiB rings, 192 KiB patcher/USSE, 24 KiB color block including two 4 KiB canaries, 16 KiB tiled S8D24 and 8 KiB planned for geometry/context host. Total requested **19,328 KiB**, including PB. Track actual allocations by pool and owner, alignment and rounding. Query the driver target requirement for this configuration. Record callbacks, diagnostic logging and runtime overhead separately. Device peak remains unmeasured.
3. **Ownership.** For each resource record acquisition success, UID/handle, base, mapped span, mapper kind and dependent consumers. Track the two shader program registrations and patched references separately. One context-owning thread submits scenes. Map the whole color block, bind its +4 KiB interior and preserve the original mapping base for unmap. Read and poison through the same uncached CPU mapping. Disallow silent pool fallback. Canaries detect some out-of-bounds writes. They cannot detect read overruns, writes of the sentinel value or stores that skip them.
4. **Partial initialization.** On failure preserve the first API error and record cleanup errors separately. Release precisely the successfully acquired resources in dependency order. An allocated UID survives a failed base lookup and must be freed. A failed map has no corresponding unmap. Release patched program references before unregistering IDs and destroying their patcher. Destroy context/target before freeing storage they may reference. Match general, vertex USSE and fragment USSE unmaps to their original maps. A failed unmap retains ownership and prevents a speculative free. Terminate GXM after dependencies have been released. Exercise a failure at each acquisition boundary and check the owned-resource ledger.
5. **Submission, completion and visibility.** Check every status-bearing call. Track scene-open, end-accepted, finish-returned and readback separately. After a draw failure attempt supported scene closure/drain on the owning context, mark the generation failed and skip its read. Persist generation and WAIT_BEGIN before the blocking finish, then WAIT_END after return. Finish is void and context scoped. Only after known completion may CPU read or re-poison storage. If scene end, hang or device loss leaves GPU ownership uncertain, stop submissions and retain live backing until supported process teardown. No second-thread free, early read or timeout-based reuse. Device tests must establish the direct uncached visibility path. A required cache operation or staging copy calls for a separately documented and retested path.
6. **Hardware acceptance.** Owner runs the same hashed Release VPK three independent times on the existing stock three-core Vita 1000 configuration. Require 16/16 ordered generations per launch, all 3,720 pixel comparisons and both canaries passing per generation, matching wait/return records, zero API/cleanup errors and orderly exit with zero owned resources. Preserve the original ceilings of 5 seconds per completion and 30 seconds per launch, measured as operational limits. Preserve complete or partial logs before relaunch. Only these physical runs establish acceptance for native drawing, completion and readback. Host fault injection, emulator results and native links are distinct evidence classes.

## Shader-free native probe — design ready, execution pending SDK

The smallest next task is a temporary two-build compile/link probe. No shader, GXM initialization, draw call or device installation is needed. Put the following translation unit in a temporary source directory as `probe.c`. Its volatile function pointers force references to the installed declarations and importer stubs without allocating device resources. Build it with the chosen SDK and repeat in two fresh directories. This tests the native build path only.

```c
#include <psp2/gxm.h>

static void (*volatile finish_ref)(SceGxmContext *) = sceGxmFinish;
static int (*volatile size_ref)(const SceGxmRenderTargetParams *, unsigned int *) =
    sceGxmGetRenderTargetMemSize;

int main(void)
{
    return finish_ref == 0 || size_ref == 0;
}
```

```bash
# Future qualification, starting in the temporary directory containing probe.c.
set -eu
for run in 1 2; do
  out=$(mktemp -d)
  "$VITASDK/bin/arm-vita-eabi-gcc" -Wall -Wextra -Werror -O2 probe.c \
    -Wl,-Map,"$out/probe.map" -lSceGxm_stub -o "$out/probe.elf"
  "$VITASDK/bin/arm-vita-eabi-readelf" -hA "$out/probe.elf"
  grep -E 'sceGxmFinish|sceGxmGetRenderTargetMemSize' "$out/probe.map"
  "$VITASDK/bin/vita-elf-create" "$out/probe.elf" "$out/probe.velf"
  sha256sum "$out/probe.elf" "$out/probe.velf"
done
```

Record SDK identity, tool banners, map evidence for **both** imports, ARM ABI, exit codes and both pairs of hashes. Matching repeat outputs qualify this probe on this SDK/host. A mismatch requires comparison of ELF sections/build metadata. Probe qualification leaves shader binding, graphics execution and cache visibility for native H3. Before H4, recover the owner-local runtime interface separately.
