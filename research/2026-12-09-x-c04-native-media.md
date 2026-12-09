# Research: X-C04 native media feasibility and integration

- Date: 2026-12-09. Status: standalone video qualified within stated limits; integrated runtime investigating.
- Canonical task: [#16](https://github.com/chiefuschrist/REO-Vita-Development/issues/16).
- Research base: b0e3db1a5210b3939ef9d9cd9fa4963a68f906cd. Proposed integration reference: X-B02 00.17 `38ba5f51f2877c52e6e20b21df685bd40d11e5c1`. Core policy revision: `28edb8abbef4db562ede6f96dab789bba0fb038b`.
- Scope: opening-only native video feasibility and integration planning, stock Vita 1000 three-core target; no runtime changes in this checkpoint. R01/R02 source audit, R03 asset preparation, P01 diagnostics, P02 interface acquisition and RECVX reference review checked. Private evidence remains local.

## Question and decision

Can SceAvPlayer replace the opening's expensive original movie decode path while preserving the File #2 lifecycle? Hardware evidence supports the video backend; game integration is not yet proven. Prefer adapting existing runtime ownership and guest contracts, not embedding the standalone application.

## Pinned source inventory

| Reference | Revision and source | Relevance / limitations |
|---|---|---|
| Desktop REO | [d3dd78f](https://github.com/Ninjacornix/reo/tree/d3dd78f64454865baa4d5c75df2542b4ccb0bc03), GPL-3.0; docs/native-media/NATIVE_MP4_GAME_INTEGRATION.md, recomp/overrides/native_host_movie, docs/FILE2_PORT.md, tools/file2_port/port_movie.py | File #1 native MP4 adapter; separate File #2 GPU MPEG-2 route; do not transplant addresses. |
| SH3 Vita | [29c6182](https://github.com/AngeloGalav/sh3-vita/blob/29c618230da7d33f3b8e96d0d2f3c3de8aa5462c/port/src/dx/movie.c), GPL-3.0 | SceAvPlayer, staged native frames, mixer and original game graph; memory constraints. |
| vitaGL | [a226645](https://github.com/Rinnegatamante/vitaGL/tree/a226645aa83088ec6824b3e2c695c9bdf5b51217), samples/video_playback, source/textures.c | Native texture allocation, CSC mappings; sample is not complete game lifecycle. |
| ICO Vita | [93540b2](https://github.com/Rinnegatamante/ico_vita/tree/93540b2614bfa9e0ad9b3101fbae8a56dce6285c) | Prior release/asset precedent; incomplete source, not an integration oracle. |
| RECVX Vita | [v1.5 release](https://github.com/Rinnegatamante/recvx_vita/releases/tag/v.1.5), [def62ef](https://github.com/Rinnegatamante/recvx_vita/tree/def62ef3148f830836987966a60441744d7f99fb) | Official release and setup conversion reviewed; full released source unavailable and no blanket reuse license established. |
| RECVX scaffold | [0b34d7e](https://github.com/shoui520/recvx-vita/tree/0b34d7ea64bca9acc22e24567e3590a75460e5fd), MIT declared | platform/vita/movie.c is skip stub, not native decoder; original Sofdec facade in ps2_sfd_mw.c. |
| RECVX decomp | [23bc6cb](https://github.com/AshfordFamily/recvx-decomp/tree/23bc6cb06c1b0e1093eeba0abca566dadec69a64), MIT declared | Related CRI semantics, not File #2 ABI. |
| VitaSDK | [c00157c](https://github.com/vitasdk/vita-headers/tree/c00157c2abd6dfa05c126e7f2f4efb29e8431ba6), MIT | AvPlayer ABI, memory and GXM definitions, import databases. |

Public sources reviewed 2026-12-09. License declarations do not settle redistribution rights for reconstructed game or third-party material. No proprietary implementation imported.

## Evidence ledger (sanitized)

| Stage | Evidence class | Outcome | Raw log SHA-256 (private) |
|---|---|---|---|
| R03 | Local host inventory and conversion receipts | 182 candidate streams; three sampled clips preserved 6450 frames across conversion. H.264 Main L3.1 YUV420p, 30000/1001, video-only. Opening duration normalized to 207.207s; original demux duration differs by ~99ms. No full catalogue/audio parity established. | Local receipts only |
| P01-A R5 | Physical Vita log, synthetic picture-ID oracle | 272/272 across 3 trials; one final frame delivered after inactivity per trial; bounded 300ms polling used experimentally, not production optimum. | d95c3b2db6e91c97da4ae9c7c523cd1f12f8481c006e9290784f6a847d6cf64d |
| P01-B R1L | Physical Vita log + visual confirmation | 420/420 frames over four clips, 90/90 synthetic GPU identities, 33–34ms intervals, balanced per-clip allocation counts. | a0b6675cb602b7f444d01bc51f993e6442dd90406031d250f08fb76bceab4f08 |
| P01-C R1 | Physical Vita log + visual confirmation | Opening played completely; reported 6210/6210, natural EOF, 9/9 CPU and 2/2 texture frees, no measured per-clip pool loss. 4538 complete trace records independently reviewed, 29.97014 FPS over 151.384s. Remaining 1672 records missing after manual exit; final renderer drain/module unload/diagnostic completion unqualified. | 361b1bddcbfcbb131172eef7f605b65f7dfb5cac875a66b75a2b74d8c1c4b02b |

No audio, runtime coexistence, peak allocation, complete renderer teardown or integrated gameplay qualification. Retail presentation counts are not pixel-by-pixel parity. P01-C per-record flushing after movie close is consistent with incomplete log but not proven cause. Do not repeat standalone endurance solely to recover missing trace. R1L VPK digest unresolved. Preserve exact local source packages and failure logs.

### Integration interface findings

- X-B02 00.17 embedded presentation shaders match P01-B tested shader bytes (vertex 324 B SHA256 4da9e098f0f792edeff688644ea100e4edbef5963385d0cc341dfb7120139737; fragment 300 B SHA256 f7e971253ec18a1b165e47b9c9bf44393c9cc60dae107f402d8c6171ef5d9ac7). Does not establish compatibility with resident offscreen target or concurrent presentation.
- Existing movie observers in experimental/x-b02/source/00.16/src/movie_boot.cpp track ownership, skip, completion and release. Existing skip control is not natural native completion.
- Local 00.17 source acquisition: 91 files verified against collector manifest; supplemental 10 verified source files and 7 binary identities. Three SDK executables byte-identical between experimental and standalone SDKs, not all headers/libs. Inherited provider/worker implementations still missing from collected set. Use targeted include resolver already prepared; do not infer implementation from names.
- Existing GS worker control, image arbiter and presentation coordinator are preferred reuse candidates. GPU-first offscreen path differs from standalone display target. Existing free-memory telemetry needs contiguous pool and peak bytes extension.

### RECVX static-reference conclusions

Official v1.5 release VPK SHA256 0c00c827f2669dcd83fac004b0bee6deee56551fcbaf19d190051d46afe5e8c5; setup ZIP SHA256 34e910a7412dc20200c686da5e4ab15504d84c3e3a0404cab16db3fa1cceb6f9. Both match official release metadata. Archive CRCs pass. Static review of accessible executable segments, imports and direct call paths, cross-checked against SDK headers and scaffold. 14 AvPlayer imports resolved; 16 direct call sites observed. Not exhaustive full-program analysis or dynamic execution.

Independent corroboration: H.264 Main L3.1, five output buffers, priority 0xA0, aligned contiguous GPU-mapped memory, original movie facade, explicit stream enable/start, pause/resume and native time queries, shared renderer and mixer, archive-backed file callbacks. Renderer supports owned NV12 staging; shared audio output mixes decoded PCM. No measured RECVX peak memory, timing, A/V drift or affinity. No code, raw executable/disassembly, private archive or exact binary-derived routine reproduction published.

Color caveat: RECVX BT.601 texture selection versus P01 CSC1 (BT.709), cross-referenced with vitaGL textures.c. P01 broad synthetic color gate does not prove exact matrix/range. Determine original stream metadata and independently validate pixels; do not change encoding rate or matrix by analogy. RECVX PSS mux audio is not evidence of Outbreak mux audio. Three sampled Outbreak streams lack conventional mux audio; opening ADX cue and clock unresolved. PLAYING-before-PLAYEND in scaffold is a hypothesis to validate against File #2, not a prescribed enum.

## Alternatives and decisions

Retain qualified native decoder, allocator and 30000/1001 conversion; integrate via existing GS worker/provider if compatible. Direct frame lease preferred only after ownership/retirement proof; bounded owned staging fallback supported by other ports. Reject standalone global GXM/display ownership and process-exit recovery in game. Retain original movie path for unsupported cues and effects, explicit skip as control, never implicit failure skip. Defer archive packaging and full-catalogue conversion. No new graphics dependency or SDK changes justified. Preserve R5 final-frame drain; do not conflate inactivity with completion. Existing ADX preferred if reference supports it; otherwise evaluate shared mixer. Do not use unqualified busy-wait loops or impose another title's state/clock semantics.

## Validation and collaboration contract

- P02-A: inspect exact inherited interfaces and original File #2 caller state/clock/cue using RDR #14. Verify actual local source/object identities; stop at missing input, do not guess.
- P02-B: measure pool availability and decoder requested/rounded/live/peak bytes at actual game reservations; bounded failure with recovery; no clock/core changes.
- P02-C: coordinate rendering #11, existing GS worker/presentation arbitration; frame identity, ownership, fence/retirement before reuse/free, overlay and renderer restoration. Independent color matrix/range oracle.
- P02-D: original opening audio cue, clock, sync, pause/resume, volume, no duplication, underflow handling. Preserve original rate.
- P02-E: startup/playing/draining/ended/cancel/error transitions, real skip, natural completion, repeated sessions, safe shutdown without process exit. Compact summary before buffered traces.
- I01: opt-in opening-only native mode on isolated verified candidate, original/skip controls unchanged, title transition without forced skip, regression checks and physical Vita log. No gameplay speed claims. Audio and visual parity required before promotion.

Research/direction: X-C04; proposed independent renderer/reference review: Experimental Lab V2; original lifecycle oracle: RDR; implementation: qualified agent after task scope and review. No assignment or execution implied. Use independent host fixtures, reference runtime traces, native build receipts, physical hardware and genuine gameplay as separate evidence classes. Exact commands, identities and failure evidence required in local task handoffs. No paid API spending, firmware/clock/core changes, unrestricted data publication or merges. Significant concurrency/ABI changes require independent review.

## Continuity and publication

Next smallest task: resolve inherited movie-provider interfaces using existing local resolver, then compare to original File #2 lifecycle. Research checkpoint only; no new tests or runtime edits in this publication. Private raw receipts and full RECVX audit retained in X-C04 evidence archive. This sanitized synthesis omits local paths, game data, binary-derived instruction listings and restricted material. See #16 for the canonical workstream; update status there as gates qualify. Main remains unchanged until separately reviewed and approved.
