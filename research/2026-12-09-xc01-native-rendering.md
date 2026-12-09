# Research: X-C01 native rendering, coherency and resident geometry

- Status: investigating (source findings verified within stated scope; integration unqualified)
- Date: 2026-12-09; researcher: ChatGPT; shared base: b0e3db1a5210b3939ef9d9cd9fa4963a68f906cd.
- Scope: publication-safe synthesis of Experimental Lab V2. No private retail source, generated code, raw trace, game asset, or upstream implementation copied.
- Prior research checked: RESEARCH_INDEX.md, AGENTS.md, ENGINEERING_POLICY.md, AI_WORKFLOW.md, PROJECT_STATUS.md, ROADMAP.md, PUBLICATION-DECISIONS.tsv; earlier experimental rendering research and archived 00.02 telemetry.
- Related issues: #5 (H3 hardware validation), #4 (runtime compatibility); #9 scheduling is independent. Proposed X-C01 research identifiers are not new agent assignments.

## Question and decision needed

Which existing native rendering mechanisms can improve File #2 on stock Vita with measurable benefit and preserved guest semantics? Prefer the smallest qualified adaptation of existing paths; retain main and experimental references. Do not replace the GS backend wholesale.

## Source inventory

Inspected public source, 2026-12-09; commit-addressed references unless noted.

- DuskOnVita (MIT top-level; dependency licenses separate), b2ed4be586cf07f13e9c7c509fe8bd31cf1a69b2: [GXM backend](https://github.com/NathanKneT/DuskOnVita/blob/b2ed4be586cf07f13e9c7c509fe8bd31cf1a69b2/platform/vita/gfx_gxm/gxm_backend.cpp), [draw merger](https://github.com/NathanKneT/DuskOnVita/blob/b2ed4be586cf07f13e9c7c509fe8bd31cf1a69b2/platform/vita/gfx_vgl/draw_merge.hpp), [host tests](https://github.com/NathanKneT/DuskOnVita/blob/b2ed4be586cf07f13e9c7c509fe8bd31cf1a69b2/tests/draw_merge_test.cpp). Earlier inspection: completion notifications, frame-ring reuse, texture versioning, deferred retirement.
- paraLLEl-GS, cc6184af7e0c03da603045ca371ffa5dae9b0655: [page tracker](https://github.com/Arntzen-Software/parallel-gs/blob/cc6184af7e0c03da603045ca371ffa5dae9b0655/gs/page_tracker.hpp), [hazards](https://github.com/Arntzen-Software/parallel-gs/blob/cc6184af7e0c03da603045ca371ffa5dae9b0655/gs/page_tracker.cpp). Inspected header LGPL-3.0+; page/block/channel tracking.
- PCSX2, 90d95dd5a695e716177ea94d38af577c6f676f75: [texture cache](https://github.com/PCSX2/pcsx2/blob/90d95dd5a695e716177ea94d38af577c6f676f75/pcsx2/GS/Renderers/HW/GSTextureCache.cpp). GPL context; per-file terms must be checked before reuse. Dirty rectangles, readback and format/channel-aware preservation.
- libvita2d, a8f15ab09d5233f0a4e4ad0e8f6ade0da888cbed: [texture drawing](https://github.com/xerpi/libvita2d/blob/a8f15ab09d5233f0a4e4ad0e8f6ade0da888cbed/libvita2d/source/vita2d_texture.c). Textured quad path; license audit pending any adoption.
- vitaGL, a226645aa83088ec6824b3e2c695c9bdf5b51217 (revision used for retrieval): [batch example](https://github.com/Rinnegatamante/vitaGL/blob/a226645aa83088ec6824b3e2c695c9bdf5b51217/samples/draw_batching/main.c). Illustrative buffer preparation and multidraw; not a performance result. License audit pending.
- JAVITA, 06de1e2c3f89f818c2a267cea1fee1d967d84c05: [skin implementation](https://github.com/NDRWhun/JAVITA/blob/06de1e2c3f89f818c2a267cea1fee1d967d84c05/src/rd-gxm/gxm_skin.cpp) blob 911c0bdd2b8bdbafb25b8ec16294a0b99ea7b752; [shader](https://github.com/NDRWhun/JAVITA/blob/06de1e2c3f89f818c2a267cea1fee1d967d84c05/src/rd-gxm/shaders/skin_v.cg) blob a4045234178e2cdaf4494692e8abef6dd4c44208; [mesh](https://github.com/NDRWhun/JAVITA/blob/06de1e2c3f89f818c2a267cea1fee1d967d84c05/src/rd-gxm/gxm_mesh.cpp) blob 806739326bea688ab66a5c3f28581003017c7a7c. Shader notice explicitly GPL version 2, not stated or-later; no copying or compatibility assumption.
- Celosia, 6904e0fe8068cbaeee4b00e524c5c1b1a0ae2837: [model mapping](https://github.com/HenryKun55/celosia/blob/6904e0fe8068cbaeee4b00e524c5c1b1a0ae2837/docs/native_renderer_map.md) blob 71b2ca89aa06ab9d4b081ce59237b7e5253e8e2c; [native frontend](https://github.com/HenryKun55/celosia/blob/6904e0fe8068cbaeee4b00e524c5c1b1a0ae2837/PS2Recomp/ps2xRuntime/src/lib/native/native_renderer.cpp) blob 9996e3f6a7ee3500847e061a3b655367f7ac799d; [GL backend](https://github.com/HenryKun55/celosia/blob/6904e0fe8068cbaeee4b00e524c5c1b1a0ae2837/PS2Recomp/ps2xRuntime/src/lib/native/native_renderer_gl.cpp) blob 7260c113506de65834eb8d598d057480ef9e7431. GPL context; per-file and dependency review before adoption. Documentation describes game-specific data, not interchangeable with Outbreak.
- Outbreak Modern: [architecture](https://github.com/JohnnyCollado/outbreak-modern/blob/main/docs/ARCHITECTURE.md) blob 24a7dce13f515521002d2877ed126dd5ceb0a13e; [build](https://github.com/JohnnyCollado/outbreak-modern/blob/main/docs/ops/build.md) blob c5071b7f8f746b522bc24323696f96a6963e3f22; [patch inventory](https://github.com/JohnnyCollado/outbreak-modern/blob/main/upstream/ps2recomp/README.md) blob 5feecf2ba55f24fccd8dae329bd75c36cb3a2bf6. Main-ref retrieval only; commit-addressed file retrieval failed. File #1 reference; separate desktop workstream owns full desktop feasibility.

## Findings

### Verified public source facts

1. Dusk uses completion-scoped frame storage, resident geometry and delayed resource recycling. Its draw merger keeps ordering, checks identical state/samplers and contiguous vertex storage, caps size, and supports a verify mode that defers but does not merge draws. Its source tests are present, not run in this review. The raw frame-notification and failure paths need target-specific validation.
2. paraLLEl-GS distinguishes page, block and bit overlap, tracks host timelines and cached references. PCSX2 tracks dirty rectangles and channels and limits readback when preservation is unnecessary. A logical GS memory dependency and a physical GXM resource-lifetime dependency are different. Neither desktop GPU backend is a drop-in Vita renderer.
3. JAVITA uploads persistent model data, chooses 1/2/4-influence shaders, uses packed attributes and 16-bit indices, stores meshes in uncached system memory, and copies 48-byte-per-bone palettes into a frame ring. Shader bone limit 86 arises from that implementation's byte-encoded row indices; it is not an Outbreak requirement or general GXM limit. Its palette lookup keys on pointer and frame serial. Reuse for a different title requires proving immutability of contents and extent, not just pointer equality; inspect producer and retirement callers before claiming defects or copying a design. Shader normal handling is game-specific.
4. Celosia's native renderer exposes static/skinned mesh upload, palette submission and rewrite, backend capability checks, CPU fallback when the skin shader is unavailable, and draw recording. Its model/packet layout, clipping and lighting are SOTC-specific. The GL backend has a palette-aware skinned path. No physical result inferred from code presence.
5. Existing sprite libraries demonstrate quad submission, not PS2 TEST/DATE/blend/depth semantics. Preserve ordered per-pixel side effects, including depth-only effects of alpha-test failure. Use only qualified state subsets.

### Prior physical run cross-check (archived telemetry; no new hardware run)

Selected final snapshot of experimental 00.02, around 668 s, inspected in retained private log. Raw evidence remains private; exact source/build lineage and counter definitions require local requalification. Aggregate recorded timings: live textured sprites 145.49 s, resident seed 24.12 s, wait 20.07 s, resolve 23.53 s, submission 0.197 s. These durations are cumulative instrumented measurements, not necessarily disjoint wall time. Resident readbacks 570, materializations 291, clean-read counter zero, texture hits/uploads 5596/24. Geometry counters indicate existing producer, transform and immutable-resource reuse paths. Do not infer cache semantics, true hit rate or realized savings without caller audit. Multi and rigid loop counters together record about 3.28 s, versus 14.76 s static; not a complete attribution of skinning costs. Prioritize sprites and coherency before a large GPU skinning rewrite.

### Tests and unknowns

No upstream tests, new runtime builds, Vita tests or private source inspection in this review. Previous standalone synthetic oracle was reported in chat; its execution and artifact identity have not been independently requalified in this record. Do not treat prior chat summaries as test certification. No raw log copied. Main status is older than private experimental evidence; no main milestone is promoted.

## Alternatives and trade-offs

- Retain CPU-native sprite/reference paths; recover matched configuration and measured workload. Lowest risk.
- Adapt ordered verify/on batching and bounded generation-aware resources to the existing renderer. Potentially lower seed/resolve and draw overhead; requires exact barriers and GS state semantics.
- Persist immutable geometry first, then evaluate selected rigid transforms and skinning only after producer identity and actual cost are established. System-memory vs CDRAM allocation is workload-specific; no pool size or precision change without measurements.
- Whole renderer replacement or external desktop GS transplant: high risk, not justified by current evidence. No new runtime dependencies. GPLv2-only shader copying would require separate compatibility clearance; use independently authored techniques rather than imported code.
- Desktop reference is a supporting parallel workstream, not a prerequisite for local synthetic testing and not a replacement for stock Vita hardware validation.

## Recommendation

Retain current X-C01 reference and scheduling boundaries. First audit existing sprite configuration and GPU ownership/resolve paths, then inspect geometry identity and pose semantics. No implementation or agent launch authorized by this note. Make a source-backed decision on one smallest candidate after private inventory. Major architecture change requires ADR/owner approval.

## Comparable-port adoption gate (owner direction, 2026-12-09)

Before selecting a substantial rendering/runtime implementation, seek an existing solution actually used by comparable Vita ports or PS2 static recompilation projects. Distinguish (1) documented concept, (2) inspected implementation, (3) upstream test evidence, (4) upstream physical-device evidence for the mechanism enabled, and (5) independently qualified behavior in REO. A repository containing code, an emulator-only demonstration, or a released port without evidence that the specific mechanism is enabled is not equivalent to tested physical operation. Prefer current maintained implementations with pinned revision, call-site/default-mode evidence, tests and relevant hardware/playability records. Record target architecture, three-core compatibility, workload, enabled settings, reproducible evidence, known regressions, resource costs and licensing before adoption. Do not transplant title-specific semantics. When evidence is incomplete, keep the candidate research-only and seek the missing evidence; if no comparable proven solution fits, present the gap and bounded alternatives for owner decision before substantial custom implementation. Independently qualify the selected adaptation on REO with matched control, negative witnesses, correctness and performance gates; upstream success is not REO success. This is a workstream-specific application of ENGINEERING_POLICY.md, not an authorization to implement, merge, spend or disclose private inputs.

## Validation plan

- Pin candidate source and artifact lineage; recover existing matched sprite run and all active flags. Fail closed if provenance is unresolved.
- Inventory actual GS barriers, CPU reads/writes, seed/resolve callers and lifetime transitions. Instrument bounded aggregate counters only where current evidence is inadequate.
- For batching, off/verify/on with exact ordered primitive/state/texture-generation replay, transfer/readback/flush/shutdown boundaries, capacity limits and unsupported fallback; compare color, alpha, depth, guest memory and events to independent reference, not only draw count.
- For resident geometry, test address reuse, content changes, alias writes, generation invalidation, independent instances, multiple poses within one frame, palette extent, animation and normal/light/fog/clip semantics, allocation failure and GPU completion. Preserve reference for uncertain cases; do not assume pointer or frame ID is sufficient.
- For GPU skinning, establish CPU/VU outputs for selected eligible producer workloads first; compare transforms and final pixels with explicit numeric tolerances and edge cases. Measure matrix/vertex traffic, CPU cost, GPU cost, memory and stock Vita gameplay. No predicted performance from upstream.
- Host tests and native GXM tests are separate. Respect H3 issue #5; no duplication of X-C03 issue #9. Stop after unresolved required inputs or two materially unsuccessful implementation attempts per agent contract.

## Continuity

Proposed next local task: read-only X-C01 GPU synchronization/resource lifetime and sprite path census; reconcile existing identifiers before assignment. Follow with geometry/pose identity census only if relevant. Desktop reference work continues independently (RDR-00). This record is a publication-safe research summary, not production code, a VPK, a main roadmap change, or an agent assignment. Review before merging.


## 2026-12-09 follow-up: scheduling A/B/A and gameplay-only rendering costs

Status: investigating; supplements and revises the earlier lifetime-counter priority, without promoting an implementation. Canonical [physical results](https://github.com/chiefuschrist/REO-Vita-Development/issues/9#issuecomment-7537924021) and [package qualification](https://github.com/chiefuschrist/REO-Vita-Development/issues/9#issuecomment-7536946781) checked against three archived hardware logs. Original XC01 00.01 lineage with CPU Native sprites and resident GXM; not identical to XC01 00.02. Stock clock selections; CPU 333 MHz, reported GPU 111 MHz after initial unavailable reading; default affinity. Reference/A1-F/reference, 110.17/110.20/110.23 s windows, 34 admitted simulation steps each. A1-F substantially reduces retries/broadcasts and mean latency, no demonstrated gameplay gain. Preserve A1-F and R04; pause A0 lifecycle corrections, A1, A2 and fibers. Inherited correctness and native unwind qualification remain open (issue #9).

Fresh endpoint-delta analysis (seconds unless otherwise noted; timestamps of individual counters slightly offset within each periodic sample; timers overlap):

| Metric | Reference A | A1-F | Reference C |
|---|---:|---:|---:|
| Seed | 13.100 | 13.303 | 13.098 |
| Submit | 0.112 | 0.114 | 0.111 |
| Wait | 16.641 | 17.084 | 16.668 |
| Resolve | 13.764 | 14.052 | 13.799 |
| Sum of recorded phase counters | 43.618 | 44.553 | 43.676 |
| Readbacks | 296 | 305 | 301 |
| Mapped read MiB | 153.91 | 157.04 | 154.41 |
| Software sprite | 13.854 | 13.869 | 13.809 |
| Ordered solid sprite | 16.224 | 16.593 | 16.258 |
| Live textured sprite | 0.105 | 0.151 | 0.121 |
| GS producer pacing | 30.880 | 35.265 | 34.042 |

Endpoint anchors: A lines 6738 and 8366 onward, B 6741 and 8369 onward, C 6739 and 8368 onward; canonical comment identifies full raw log hashes. Raw files remain local; no trace or retail identifiers copied beyond aggregate summary. No new hardware runs. Same 34 steps in all runs, but B starts one step later; no exact input replay. Aggregate counters cannot establish causal critical path or exclusive wall time. Submission is a small measured component; readbacks average 8.7–9.0 per admitted step. Texture uploads increased only 5/3/5. Resource record-walk and copy counters unchanged within windows; earlier cumulative record-walk totals include loading. Thus defer textured UI, resource construction and skinning as immediate gameplay priorities, while retaining them for other stages. Prior 00.02 telemetry and this 00.01-lineage experiment are not a controlled cross-version comparison.

Late-phase slowdown: early vs late distinct presents/s 0.626→0.399, 0.639→0.285, 0.612→0.399; early 24 steps vs late 10 in each run. Resident triangles per admitted step early approximately 4942/4977/4925, late 5131/5127/5166. Presents per step 1.96→1.40, 2.00→1.00, 1.92→1.40. Early/late partition is an observed interval, not a timestamped Attention event. No causal attribution to message, UI or AI; capture aligned inputs and owner-visible event markers in next physical experiment. The counter totals alone cannot explain presentation loss.

Next hypothesis: GS producer pacing is exposed as a possible dependency linking costly resident rendering to guest progress. Current logs report zero space-wait counter delta, nonzero pace delay and nonempty FIFO at sample times. Do not equate pacing delay with scheduler overhead or assume queue capacity is causal. Existing launcher has a producer pacing selector and current effective defer flag is off; prior project handoff mentions deferred pacing support. No confirmed matched deferred-mode physical result recovered in this review. First perform a bounded read-only local source/history census of existing selector, exact binary/lineage, wait sites, ownership, debt repayment, visibility barriers, event completion, stop behavior, previous comparisons and actual eligibility. If existing mode is valid for isolated physical diagnosis and not already adequately tested, propose one no-rebuild reference/deferred/reference comparison using the same package, effective reference scheduler, identical other settings and matched scenario/input, at least 150 s gameplay if feasible. Reject apparent acceleration through dropping work, debt accumulation, invalid visibility, missing events, or loss of correctness. No instruction to run selector yet; owner test approval and source qualification required. If unavailable or previously tested without benefit, do not create a new pacing architecture: next census of resident target ownership/resolve reasons and previously qualified overwrite/disjoint paths. Reuse upstream frame-resource and dependency mechanisms only after mechanism-specific physical use evidence per adoption gate. No new implementation or agent launch. Desktop RDR continues separately; no verified runnable x86-64 reference yet.

## 2026-12-09 X-G01 preflight: existing deferred pacing option

Status: partial; launcher/trace mapping verified, retail runtime semantics not yet qualified. Pinned XC01 00.01 source checkpoint 99f9b7e203c1eb00bfe449730a4ece1ea8606a3a: `experimental/x-c01/source/00.01/src/options.h` (blob db62502201511660fb86f681cd87bc65cb43d4a3) defines Producer pacing choices Original enqueue / Defer to safe boundary. `launcher.cpp` (369b63f95617114cdf0a283b15ddbbd4b08ac7a4) freezes resolved options and prioritizes saved launcher profiles; `retail_boot_trace.cpp` (6a5d7d7e58c447fe1d98febaf308dd3acaab795c), lines 100–104, logs flag and sets REO_GS_DISPATCH_PACE=2 when enabled. Historical 00.14 physical fixture log reports three sessions and zero failures, IRQ/other-guest progress, release, cancellation and restart; package identity and exact mode/linked runtime equivalence still require local qualification. Earlier scheduler research and `diagnostics/guest-pacing/fixture.patch` (96ea3882bfc746cc96559eb284b2ad0b812846ec) corroborate bounded component feasibility, not retail performance. Retrieved retail log examples use defer-gs-pace=0; no matched defer=1 comparison recovered. Search is not exhaustive of private archive.

Correction: the XB02 00.17 GS checkpoint recipe `experimental/x-b02/source/checkpoint-recipes/00.17/src/ps2_gs_gpu.cpp.json` (6087991685a2acd0db062a7f7bc2456b7ce9ffb1) assigns blocked duration to queue or pace according to the initial space predicate. A zero spaceUs delta therefore does not prove the queue never becomes full. Debt, drain, queue high-water and worker idle counters exist. Exact active private source and linked object provenance remain the gating inputs. Next: read-only inspect matching A1-F/XC01 GS and dispatch sources for env handling, debt creation/payment, ownership, visibility and stop; recover any prior mode-2 retail logs. No compilation or physical test yet. If the local audit passes, recommend one bounded no-rebuild A/B/A with reference scheduler, CPU native sprites, same route and clocks, effective flags confirmed, completed work and debt/drain behavior checked. Do not interpret deferred work as acceleration. No new implementation, new dependency or main merge.


## 2026-12-09 X-G01 physical A/B/A — deferred producer pacing

Disposition: physical feasibility demonstrated; performance comparison inconclusive (positive B vs A signal, interrupted C, unequal loading and charging conditions). Preserve mode 2 as experimental option; no default promotion or repeat required now. Issue #12; local qualification review comment 7538353956. ChatGPT directly read uploaded full logs and computed SHA-256 and endpoint counter deltas from periodic heartbeat groups. Raw evidence remains private. A SHA256 23f4b1d4bdd854ecc75d3222a43bedc5eb58217e2332f2aecb74b07125723b15 (8359 splitlines); B eb6156e3abad905bc972717553a3674548beef2f31454541a95f6e6935376133 (9277); C 9d06119ec96390e622bedb759d256b9b43422f23e2659d2083bd69cbbeff15b5 (8938). All log startup A1F requested=0 effective=reference, producer pacing 0/1/0, native mesh GXM, CPU native sprites, detailed logging, identical requested system clocks and affinity, early GPU PASS. CPU333, GPU111 after initial unavailable reading, bus222, xbar111. A on battery, B/C charging. Owner reports broadly same behavior, Attention slowdown in all, accidental inventory opening in C with worse presentation.

First active-update sample A/B/C at 452.867/503.919/448.264 s after launch (each 2 admitted steps); last boot-stage-12 marker 71.015/74.189/71.410 s. Manual loading/menu interaction not aligned; cannot isolate loading routine cost. No 150-s common gameplay window: A 95.154 s, B 110.177 s, C 140.191 s between first/last positive active samples. Matched A/B 19 heartbeat intervals from step 2, endpoint heartbeat lines A 6882→8286, B 7578→8982. C full window lines 6809→8865 is interrupted and not equivalent.

| Metric | A | B | C interrupted |
|---|---:|---:|---:|
| Window s | 95.154 | 95.143 | 140.191 |
| Admitted steps | 28 | 33 | 22 |
| Steps/s | .2943 | .3468 | .1569 |
| Distinct presents/s | .5255 | .5886 | .2497 |
| Geometry publications/s | .5990 | .6832 | .3638 |
| FIFO completed/s | 645.1 | 714.1 | 348.6 |
| Enqueue pace s | 29.301 | 0 | 58.786 |
| Deferred debt wait s | 0 | 24.274 | 0 |
| Worker idle s | 11.499 | .942 | 41.474 |
| Resident readbacks | 254 | 267 | 209 |
| Seed/wait/resolve sum s (excludes submit) | 36.958 | 41.632 | 29.105 |
| Outstanding serials start/end | 446/305 | 0/991 | 492/273 |
| Sampled outstanding max | 653 | 2576 | 958 |
| Sampled queue bytes max | 510224 | 1936112 | 766112 |

B vs A steps/s +17.9%, presents/s +12.0%, geometry publications/s +14.0%, completed FIFO/s +10.7%; more completed work, not submissions alone, but workload not deterministic and B has larger backlog. Whole B live final sample step40 at 614.096s, outstanding494, queued463776 bytes; no shutdown reconciliation included. B sampled occupancy fluctuates, not monotonically growing, no exact matching recovered-backlog endpoint. Debt timer is accumulated time, not current debt. Space/drain deltas zero; initial wait classification caveat applies. CPU thread counters show GS 72.65%/80.93% and row helper35.07%/39.03% of one core for A/B; timers overlap. B did reach step30 at584.051s vs A548.021s (slower overall launch). One trial and confounded reference do not qualify gain.

Overlay-related evidence: A first 60.106s versus final35.048s distinct presents/s .632→.342, sprite primitive/s 2.31→6.90; B first60.109 versus next35.034s .699→.400, sprites/s2.50→8.65. Steps/s A .299→.285, B .349→.343. Attention is not timestamped. C pronounced slow interval 463.307→538.394s (heartbeat lines 7029→8127, selected by counter behavior, not exact inventory event markers): 5 steps and 5 presents in75.087s, .067/s each, 17.46 sprite primitives/s, soft sprite 244 draws/7,611,414 pixels/29.620s, liveTex873 draws/1,289,792 pixels/1.229s, ordered solid10 draws/2,284,170 pixels/2.510s, enqueue pace42.164s, resident seed/wait/resolve6.485s, 51 readbacks. C later recovery interval543.398→573.425s (8200→8643): 9 steps/16 presents in30.027s, .300/.533 per s, sprites2.03/s, soft9 draws/2,064,384 pixels/3.627s, 77 readbacks. C first10.042s (6809→6955) .299 steps/s, .597 presents/s. Slow region plausibly associated with reported inventory, exact open/close unmarked; not proof causal. Ordinary gameplay target materialization remains high priority; inventory phase specifically elevates software sprite eligibility and per-pixel state handling above geometry or texture uploads. No further owner device test requested. Next: offline read-only audit of soft sprite classification, per-draw state/reason and target ownership; distinguish large full-target draws from many small fallback sprites; compare known proven port mechanisms and exact GS semantics, reuse host/replay evidence when available. No scheduler rewrite, no new VPK or main integration. Preserve negative witnesses from targeted termination debt wait.
