# X-B02 00.14 hardware handoff

The integrated candidate targets REOXRT001 and the user-owned NTSC-U v1.05 File #2 disc. The first device question is whether the production TFX path can draw, depth-test and blend a textured triangle on the GS worker. The second is how many original gameplay strips and fans it actually commits. A startup pass answers only the first question.

**Verified VPK**  
`X-B02/00.14/REO-X-B02-00.14.vpk`  
47,164,684 bytes · SHA256 `863ffff8a94a98eb1e44af47e927c1587ca50fc2c992835989c66eb3b0368583`

## Install and run

1. Install `REO-X-B02-00.14.vpk` with VitaShell as an update to REOXRT001. Retain the existing `ux0:data/REOXRT001/file2/data/` tree, including `SLUS_209.84`, `0FLIST.DIR` and extracted game files. Local VPKs for 00.12 and 00.13 remain available for reinstall.
2. Copy the eight empty files from `hardware-flags/` into `ux0:data/REOXRT001/`. They are `gxm-qualify.flag`, `gxm-geometry.flag`, `fast-geometry.flag`, `fast-load.flag`, `perf-mode.flag`, `no-save-boot.flag`, `fast-boot.flag` and `skip-intro-movie.flag`. Start with optional `coarse-texture`, `sprite-reference`, `gxm-raster`, `gxm-present`, `auto-title-start`, `defer-gs-pace`, `original-vu` and `original-hotpaths` flags absent. Flags are read on a fresh launch.
3. For a short qualification run, also create an empty `gxm-probe-only.flag` in the same directory. The process returns following qualification, before retail ELF loading. The useful output is the log. Archive it, then remove this flag for the gameplay run. Alternatively, use the supplied eight flags alone to qualify and continue directly into the game.
4. On the integrated run, use physical Start and repeat Test 14's Single Play, New Game, scenario and character choices. At the same playable camera, collect at least 60 seconds with a short movement and action input. Record any room transition, missing menu logo, texture shimmer or transparency difference. Save `ux0:data/REOXRT001/logs/retail-boot-xb02-00.14.txt` before every relaunch. Startup truncates this file.
5. For a quality-preserving accelerated CPU comparison, remove `gxm-geometry.flag` and `gxm-qualify.flag`. For the 00.12 reference software triangle route also remove `fast-geometry.flag`. Keep `fast-load.flag` when comparing rendering so loading configuration stays constant. To reproduce the coarser 00.13 CPU texture approximation, enable both `fast-geometry.flag` and `coarse-texture.flag`. Native sprite acceleration and the physical pad remain available in all three runs.

## What changed in the production GXM path

The 00.13 physical log had an all-zero calibration and zero retail hardware draws. The local VitaSX2 DF32M_S8 validation checks that bit 31 stores M, the coverage-enable bit. The old X-B02 path seeded the depth plane as positive floats and omitted the M bit. The candidate sets M inside each imported drawing span, including a draw with Z disabled, while preserving the normalized depth magnitude. Both polygon faces explicitly enable filled fragment rendering. An on-device causal test remains outstanding.

The early control item opens the same worker, context, render target, shaders, upload buffer, DF32M_S8 attachment, stencil and swizzled resolver used by subsequent retail triangles. It uses detached private guest-format storage. A deployment without the early flag runs the same checks on first geometry use.

| Logged stage | Evidence |
| --- | --- |
| GS owner, context and patcher, RGBA target, TFX registration, DF32M target | Worker TID, progress through initialization, target format and 1024-pixel pitch. API failures identify the operation. |
| COPY | White inside and zero outside a triangle using the existing ordinary color transport. |
| TFX solid | Guest RGBA word `800000ff`, guest Z zero. If this stage fails the code tries the pinned VitaSX2 mask-update quad and retests. |
| TFX depth/discard | A farther green triangle fails Z, then a nearer transparent green triangle fails its alpha test. Red and guest Z `00800000` must survive. |
| TFX textured | A nonuniform 8×8 texture must produce texel `40704230` at the selected interior pixel. |
| General and native GS blend/Z | Source `40704230` over `80100804` must produce `4040251a`. The raw exterior seed must survive. A failed normalized destination import can retry with the native-color DECAL shader. |
| Final result | Core solid, depth and texture stages and at least one blend route must pass for full qualification. General blend and native CT32 bin 7 blend are gated independently. 16-bit targets get a further probe on first use. |

Each TFX stage reports bind/draw and end results, completion, inside/outside raw color, raw DF32M, stencil and resolved guest values. Raw color starts at `deadbeef`. Uncovered guest pixels must retain the background. A core failure declines the broad route. A detached retail validation or draw failure disables further submissions on that geometry route and replays in order in software. The existing simpler geometry path has its own calibration. A live log with increasing `GXM TFX scenes/readbacks` and `list/strip/fan` after scenario entry is the relevant device evidence.

## Geometry coverage and ownership

00.13's `batch` value counted rejected triangles, including every triangle in a rejected packet batch. It combined singleton count, state-run count, bounds, work below 128 estimated pixels, an enclosing rectangle more than six times the summed work estimate, color format, fog and AA1. The 211,228 recorded rejections cannot be apportioned retrospectively. The new `previous batch limits` line exposes each original condition separately. A triangle can increment several columns. The CPU state bin measures the software pipeline population and cannot classify every previously rejected batch independently.

00.14 admits a textured, blended, Z-tested, DATE-disabled singleton with at least 256 estimated pixels. Multi-triangle groups can qualify at 32 estimated pixels, with up to 64 state runs, a rectangle up to 64 times the estimated work, and the existing 192-triangle bound. The general path retains supported CT32/24/16/16S, eligible Z32/24/16/16S, single-pass alpha tests, write masks, eligible DATE, disjoint storage and bounded textures. The additional native GS blend shader targets CT32 bin 7. Fog/AA1 flags are eligible with the same lack of triangle fog and edge AA as the software reference. Unsupported tests, multi-pass alpha fail, unsafe overlap, invalid coordinates, unsupported texture regions/formats and device failures retain ordered fallbacks.

The FIFO can share a color/depth scene across compatible triangles from up to eight **already queued** complete ordinary GIF packets of one path and epoch, bounded to 64 KiB. Each packet retains its own GIF tag parser and Q reset. Redundant equal state writes preserve batch ownership, while retail register side effects and strip assembly still execute. Uploads, transfers, SIGNAL/FINISH, display/worker controls, state dependencies, incomplete packets, capacity and packet-group ends bound residency. The worker retires the group only after the final resolve. Packet wall/GIF time includes that resolve. Per-batch tile seeding, synchronous completion and dirty readback can still be expensive. The color/depth buffers persist as allocations; cross-group dirty-page ownership, direct GPU scanout and a multi-entry texture cache remain open. The CPU still merges the guest display circuits. Opaque RC2 rows now use a bulk copy and skip the background initialization they overwrite. No new full-size surface pool was added. Watch `freeUser/CDRAM` against Test 14's 13,631,488 / 95,420,416 bytes.

## CPU image quality and loading

In 00.13, enabling fast CPU triangles forced point filtering and could reuse the first shade's texture sample across four horizontal lanes. These are concrete mechanisms for blocky textures. The user's complete visual difference has no matched framebuffer capture yet. 00.14 defaults to per-pixel STQ or UV, vertex and depth interpolation and the retail TEX1 point/bilinear choice. The CPU caches the four source texels of a bilinear cell or the two shared texels of an adjacent cell only after proving that the triangle cannot write its texture or CLUT. Each pixel still computes its own interpolation weights. The hardware sampler also follows the selected filter. The coarse flag re-enables the previous approximations for comparison. Hardware coverage edges and floating-point Z remain experimental.

| Sampled PC | Retail owner and operation | Candidate behavior |
| --- | --- | --- |
| 0015F19C | 0015F110 aligns the end of a used resource region and searches linked descriptors for a sufficient gap. | Batches unsuccessful ordinary-RAM candidates. |
| 0015F7B8 | 0015F7A0 searches 16-byte metadata entries for an unused slot. | Skips occupied entries. |
| 0015F864 | 0015F810 positions a descriptor for sorted insertion. The companion descending search is at 0015F8B0. | Batches read-only traversal. Retail code links the result. |
| 001D609C | 001D6020 traverses counted words in type-5 primitive/strip data. Its outer length traversal is at 001D6070. | Both prefixes accelerated. The generated routine reads the selected word and determines its flag. |
| 001D5C4C, 001D6378 | 001D5C30 finds a tagged chunk. 001D6340 advances over count-prefixed skin-influence pairs. | Existing native paths retained. |
| 001D3A48 | 001D3A10 allocates a destination, then copies words while rereading the source length at +0x18. | Retains retail behavior, including live length and overlap semantics. |
| 0013AC28 | 0013AC20 consumes 16-bit control words, emits literal halfwords, zero runs or forward overlapping back-references. | Retains the original decoder. No transformed assets are required. |

Each native prefix advances at most 63 records. Matching entries, special mappings, tail iterations, mutations and the next original scheduling poll stay in the generated body. `fast-load.flag` selects these changes. Test 14's approximately 166.42-second scenario-task-to-first-update interval includes only 1.858189 seconds measured inside the older native record prefixes. The samples identify other work but do not assign the rest of that interval to individual functions. `XB14 heap prefixes` now counts the four searches. The `FRONT inclusive calls/us` summary times entry activations for movie ring setup (001C4758), retail release (00396FE0), frontend menu (0058D470), Single Play (0059CA90) and offline scenario task (006190C0). Wall times can include blocking or nested calls and exclude work resumed independently. Movie cleanup, menu resources and task transitions retain the known retail sequence.

## Evaluate Test 15

For Test 14's 573.45–657.92 s interval, the deltas were 26 new submissions (0.308/s), 27 admitted simulation steps (0.320/s) and 53 valid publications following new geometry. GS CPU increased by 75.144 s, game CPU by 22.497 s, GIF by 71.146 s, packet raster wall by 43.102 s, the raster timer by 24.863 s, and native VU by 13.146 s. Timers overlap.

Use the same interval boundaries when computing rates on the new device log. Divide committed retail TFX list/strip/fan deltas by the corresponding total primitive deltas for coverage. Compare `admittedSimulationSteps619d30`, new image submissions, observed motion, texture hits/loads, GXM seed/submit/wait/resolve, additional joined packets and peak memory. The 1 and 2 FPS goals remain hardware targets. If coverage rises but readbacks consume most GS time, extend page-level target ownership across compatible groups next. If calibration fails, preserve the first complete stage block. If the wider batch gate still dominates, its independent predicate counts identify which limit to address.

## Provenance and local validation

VitaSX2-NG checkout `51efeb4c8c93702f27f68e2e755e07409a848a28` supplies the context, memory and patcher adaptations, TFX shader family, raster state, DF32M mask handling and mask-update draw pattern. See `../../upstream/vitasx2/pcsx2/vita/GSDeviceGXM.cpp`, `VitaGxmTexture.cpp`, and `gxm/shaders/` there. The new shader payload is the existing locally compiled `vitasx2_tfx_gs_blend_f.gxp`. The wrapper credits the 2026 VitaSX2-NG Project and the general TFX credits the 2002–2026 PCSX2 Dev Team, GPL-3.0-or-later. `../../upstream/vitasx2/COPYING.GPLv3` and `../../X-B02-final-sync/PROVENANCE.md` hold the existing notices and dependency record. Shader byte identity is checked against `../../build/shacc-full.OvtUpW/compiled-gxp/`. The reviewed VitaStation2 revision `06ea2c1e4e7c38357a6eb4dc7efb83b7087792b3` is a design reference for dirty blocks and readback boundaries (BSD-2-Clause). This candidate imports no code from it.

The native retail source and game archive require the prepared private kit, recovered REO v1.0.21-rc1, matching PS2Recomp Dependency-Sources, local retail ELF and VitaSDK. The REO fork declares GPL-3.0-only for fork contributions and MIT for earlier REO code. PS2Recomp's matching release carries GPLv3. Locally generated retail material, shader adaptations and the VPK stay private.

From this directory run `python3 build.py` then `python3 verify.py`. The incremental link reuses the retail ARM archive, native VU implementations, controller, no-save and older sprite components. `logs/verified.txt` records the actual VPK, size and digest. `logs/00.14-final-build.txt` records compilation and packaging. For the host checks run `sh checks/run_raster.sh`, `python3 checks/check_walks.py` and `python3 checks/check_progression.py`. Scalar and lane replay logs cover full VRAM, the serial probe oracle, strip/fan/list routing, failed detached validation, singletons, grouped-packet eligibility and exact quality-mode sampling with varying Q. Loading checks compare 262 generated-function invocations, registers, delay state and fixture RAM. Four retail-instruction fixtures cover the title/menu input path and a separately seeded offline task. Host replay uses modeled GPU fragments. Retail shader execution, queue residency under real load, room movement and sustained FPS require the physical test.
