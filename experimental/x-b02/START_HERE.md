# X-B02 experimental lab — start here

Checkpoint: 2026-12-08. This branch is isolated from production main. Objective: run original File #2 retail code through native ARM static recompilation on physical Vita, prioritize boot and gameplay progression over production qualification. No general-purpose PS2 emulator execution path.

## Evidence status

The following is a transcription of the operator's hardware observations and local Codex build reports, not independent remote builds. Source synchronization is pending. This branch is not yet a buildable source checkout.

Target: SLUS_209.84 NTSC-U v1.05; Vita title REOXRT001.
Local data: ux0:data/REOXRT001/file2/data/. Local version-specific logs under ux0:data/REOXRT001/logs/.

| Version | VPK SHA-256 | Evidence |
|---|---|---|
| 00.04 | 7eea482010b90a51d94e2027de6a47324a20d3c1031951b75b1d2c07c9b3e7f0 | First recognizable native retail NOW LOADING screen; pthread linkage fix |
| 00.05 | 889c8b2102c220e4a17a66044c1a260af4481cc31a4d08ca6705c39aae562dc6 | Extracted-file sector mode; hardware reaches typewriter text; slow sustained progression |
| 00.06 | cbc60943611ad205a71e5d5d1baf0a49f069ab78c2c070dd943231aada714c30 | Native copy and alpha conversion; 98 modeled host differential cases; hardware reaches memory-card text, no visible regression |
| 00.07 | f807aaaa81b671750f20025b6af48bcede96cc4202e96e57cfb31b7c7a758130 | 46,996,425 bytes; package verification reported PASS; hardware validation pending |

00.06 observed NOW LOADING 11.76 s, typewriter fully drawn 107.15 s; text timing 23.48 s with ambiguous start reference. No subsequent screen observed in roughly six minutes. Native copy 12 calls/2,987,008 bytes/80,160 us and alpha 7 calls/525,568 pixels/119,822 us, zero fallbacks. Counters stopped increasing during later slow phase. DMA completion counts are not FPS. 00.05 and 00.06 timings are not controlled A/B benchmarks.

00.07 report: immutable GS published image reuse and cached scaling indices; no additional 16 ms sleep following successful flip; idle sleep retained. Seven-program File #2 default specialized VU table enabled; three specialized block images and rigid/static/multibone implementations linked; interpreter fallback retained. Direct aligned base-function lookup preserves overlay-aware dispatch. Per-thread scheduler lock-depth storage reused. Native quadword copy at 0x0015EDC8 supports aligned RAM and eligible scratchpad, with original fallback; 240 modeled host differential cases passed. GXM presentation flag scales software-rendered image only, not PS2 rasterization; fallback CPU path. Deferred GS pacing flag is separate. Guest sleeps, alarms and interrupts retained.

## Next hardware test

Install 00.07 over experimental app; no retail data transfer needed. First run with experimental flags absent. Record launch-to-loading and fully drawn typewriter times; test D-pad/Cross at memory-card prompt. Capture retail-boot-xb02-00.07.txt before relaunch. Examine monotonic elapsed time, thread CPU, VU execution path, alarm lateness, scheduler, VBlank handlers, VIF/GIF/rasterization and completed vs presented frames. Positive vuWhole/vuMixed/nativeLaunches deltas establish actual accelerated execution. Compare gxm-present.flag and defer-gs-pace.flag separately only after baseline. Do not claim title screen, menu input or gameplay until observed.

## Sharing and agent workflow

Local workspace is authoritative for current source and binary artifacts until source audit and sync. Use a commit SHA for every delegated investigation; specify agent, model, reasoning effort and environment. Reuse verified implementations before writing replacements. Maintain immutable milestone hashes, sanitized evidence, source provenance, build recipes and next actions. Keep experiments reversible; do not merge into main automatically.

Share only reviewed original engineering changes, build scripts without private material, sanitized logs, manifests, research and test results. Do not upload retail discs, extracted assets, generated retail code, retail-containing VPKs/objects, BIOS, credentials, personal paths or other restricted inputs. Private repository visibility is not permission to redistribute. Review third-party license and provenance before including code: the optional GXM path reportedly reuses VitaSX2-NG GPL-3.0-or-later display/memory code. No claim of license compatibility until audited. Keep third-party checkout local until approved. Do not publish, spend money, or modify hardware configurations without authorization.

## Synchronization pending

Audit local Git status, source revisions, dependency pins, retained historical states and build inputs; stage allowlisted files only, inspect staged diff and scan for restricted content before committing. Do not fabricate historical commits if unavailable. Record omissions and local-only dependencies. Use the existing experimental/x-b02 branch, not main. Verify remote contents and commit SHA after any authorized push. Preserve original local build artifacts and logs. Current remote checkpoint is documentation only.
