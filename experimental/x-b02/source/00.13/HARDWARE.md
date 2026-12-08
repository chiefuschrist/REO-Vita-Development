# X-B02 00.13 on physical Vita

Install REO-X-B02-00.13.vpk locally with VitaShell as an update to REOXRT001. Keep the existing user-owned SLUS_209.84 and extracted retail files at `ux0:data/REOXRT001/file2/data/`. The version-specific VPK and executable for 00.12 remain in the adjoining 00.12 directory. This candidate was built and tested on the host. Device results, including resident triangle coverage, recognition of the room, responsiveness and sustained gameplay FPS, are outstanding.

| Package | Verified value |
| --- | --- |
| VPK | `X-B02/00.13/REO-X-B02-00.13.vpk` |
| Size | 47,140,979 bytes |
| SHA256 | `ef4ca0b1e350bc4c53f938084b284277fd1645d1e9697aa5522754f70198172b` |

## First run

1. Copy the **contents** of `hardware-flags/` to `ux0:data/REOXRT001/`. This supplies seven empty files. Remove any previous optional flags for GXM sprite raster, GXM presentation, deferred pacing, sprite reference, automatic title Start and original VU or original hotpaths for this comparison. Fully quit and relaunch after changing flags.
2. Start the original retail title with physical Start. Use the same Single Play, New Game, scenario, character and difficulty choices as the 00.12 run. Record the time of the offline task, the first recognizable room, and the first movement that visibly responds to the stick. Scripted navigation is absent. The existing one-shot title Start remains optional.
3. Stay in one playable camera view for at least 60 seconds. Try a brief movement and an action button. Note missing geometry, transparency, menu logo, input response and any flashing. Save `ux0:data/REOXRT001/logs/retail-boot-xb02-00.13.txt` **before relaunch**. Startup truncates it.
4. For an accelerated CPU comparison, remove only `gxm-geometry.flag`. For the 00.12 rendering and loading configuration also remove `fast-geometry.flag` and `fast-load.flag`. Keep identical boot flags, controller choices and camera view. The perf log flag can remain on in every run.

| Empty flag | Effect |
| --- | --- |
| gxm-geometry.flag | Sends eligible retail triangles, strips and fans to the GS worker's GXM context. CPU scanout and the default native sprite renderer stay active. |
| fast-geometry.flag | Enables approximate CPU triangle texture sampling, four-lane edge work, bounded sprite shade reuse, guarded parallel sprite rows and high indexed texture sampling. |
| fast-load.flag | Enables the five checked native model-record loop replacements. |
| perf-mode.flag | Emits gameplay and thread summaries each heartbeat and the full set of legacy and GXM transport details on every sixth heartbeat after the first. |
| no-save-boot.flag, fast-boot.flag, skip-intro-movie.flag | Use the same boot configuration that reached the room on 00.12. |

## Reading a run

Compare **interval deltas** using elapsed microsecond stamps. On 00.12 the supplied gameplay interval lasted about 265.47 seconds, contained 118,630 further strip triangles and 9,579 fan triangles and accumulated 229.95 seconds of raster wall time. Native VU execution was already active. The counters for GIF, raster and GS thread CPU overlap.

- `GXM TFX depth/stencil/discard calibration passed` validates the attached color/depth test draw on this device. A separate probe runs on first use of a 16-bit color attachment. `GXM TFX scenes/readbacks`, `list/strip/fan` and `resolvePixels/covered` count **retail** work following calibration. The hardware draw counter counts submissions of compatible state runs. Divide the delta of the TFX class sum by the delta of all list/strip/fan primitives over the same interval for full-shader coverage. `gpu batches/draws` also includes the simpler geometry shader. One successful probe, or solely increasing sprite counters, does not demonstrate gameplay hardware coverage.
- `TFX rejected triangles batch/tests/format/alias-or-coordinates/cache/device` counts draws rejected by the full-shader gate, some of which can use the simpler route. Inspect texture hits, replacements, decode time, upload bytes, dirty pixels, seed/submit/wait/resolve time, worker CPU, free user/CDRAM and scheduler contention together. GPU wait includes host synchronization. This kit has no separate GPU execution timestamp.
- `scenarioTask6191b0` counts offline task dispatches. `activeGameplayUpdates619bb0` counts calls from 0x006199E4. `admittedSimulationSteps619d30` counts the scenario time-step call from 0x00619A0C, after the guest's own gating. Divide its interval delta by elapsed seconds for the rate of this guest update. The interval bins on that line describe the active-worker calls. Check player response alongside this measure.
- `validPublicationsWithNewGeometry` counts completed valid GS captures that followed new triangle work. `newPresents` counts new published images handed to presentation. Compare both with progress of the scene. Capture coalescing, changing image buffers and a waking display thread can diverge from retail simulation and from the number of distinct visible gameplay frames.
- `recordWalk chunks/records/us` measures the accelerated portions of the five loops. Compare time from 0x006190C0 entry to first gameplay geometry, with the same selections. A private calibration rejection or a runtime submission error gives enough evidence to repeat the CPU-only control. Preserve both logs.

## What is in this candidate

The recompiled EE, runtime, overlays, physical controller, specialized VU and GIF assembly retain their existing ownership. The GS worker expands the retail list/strip/fan vertex kicks through the existing assembler, then stages up to 192 triangles per packet batch. Compatible changes to ALPHA, FBA, IIP and ABE can share one hardware color/depth attachment in up to 32 ordered state runs. Target, texture, scissor, transfer and other ordering barriers flush the batch. The broad path requires at least two triangles and sufficient covered bounding-box work.

The native PCSX2/VitaSX2 TFX vertex and fragment programs run on GXM. The fragment program can read its tile-local destination for ordered GS blending, destination-alpha testing and framebuffer masks. A format-specific native shader quantizes 16-bit output. The GXM depth surface tests interpolated Z and writes stencil coverage. The host imports required color/depth from swizzled VRAM across dirty 32×32 tiles, submits state runs, finishes once per scene, validates detached coverage/depth and resolves touched samples. No GPU job writes directly into guest VRAM. Runtime validation failure quarantines geometry submissions and replays the batch once. Calibration failure can leave the simpler calibrated triangle route available.

| State | Hardware or fallback |
| --- | --- |
| Color and Z | CT32, CT24, CT16 and CT16S color. Supported Z32, Z24, Z16 and Z16S use their respective swizzles. CT24 preserves the high plane. ALWAYS, GEQUAL, GREATER, disabled tests and masked depth are representable. |
| Shade and pixel tests | Flat or Gouraud, fixed UV or positive STQ, native texture functions, nearest sampling, common GS blend selectors, PABE, FBA, single-pass alpha tests, eligible DATE and FBMASK. RGB/Z writes which require a second alpha-fail pass use software. |
| Textures | Bounded one-entry decoded cache for CT32/24/16/16S, T4 and T8. Raw source bytes, resolved palette and TEXA are checked before reuse. One current decoded texture is retained in GXM memory. Ordinary wrap and clamp are supported. |
| Other paths | Single/tiny or sparse batches, excessive state runs, storage overlaps, wrapped targets, insufficient scratch space, unsupported formats, nonrepresentable tests, fog and AA use the simpler path where eligible, then software. CPU indexed high-plane reads support 8H/4HL/4HH in fast mode. The missing retail menu logo still requires device verification. |
| Fidelity and throughput | GXM coverage/edge rules, interpolated floating-point Z and nearest texture filtering can differ from the serial reference. CPU fast mode can share a texture sample across up to four adjacent lanes when dependencies permit. Depth and coverage still run per pixel. Sprites retain the 00.09 paths. Large disjoint live-textured sprites can share CPU row work. |

Render-target storage persists between calls and stays GPU-resident across a batch's state runs. At a batch boundary the guest's swizzled VRAM becomes authoritative again. Cross-packet render-target ownership, asynchronous retirements, direct display of render targets, internal resolution scaling and a general multi-entry GPU texture cache remain future work. A lower display resolution alone would leave raster costs intact.

## Scenario loading

The dominant loops traverse typed model and mesh records. File #1 mappings and the recovered raw mesh/forest and resource heap notes identify the following functions.

| File #2 entry | File #1 mapping | Work |
| --- | --- | --- |
| 001D5C30 | 001A35F0 | Find a tagged record or advance by its length at +8. |
| 001D5F70, 001D60E0 | 001A3930, 001A3AA0 | Walk primitive/vertex-index records, including count-prefixed word sequences. |
| 001D62E0, 001D6340 | 001A3CA0, 001A3D00 | Count/read skin-influence pairs in raw mesh chunk 0xC0000, with record stride 4 + 8 × count. |
| 0015F110, 0015F7A0 | 001A0F70, 001A1600 | Resource heap/metadata scans containing 0015F19C and 0015F7B8. These remain original guest implementations. |

Retail caller 0x001D6BE0 invokes the primitive-count routine at 0x001D6C80 and 0x001D6D70, the index routine at 0x001D6E44, and the skin-influence routines at 0x001D70DC and 0x001D7118.

The replacements advance at most 63 aligned ordinary-RAM records before the original iteration, branch delay slot and scheduling opportunity. Tagged scans stop before the match. Special mappings and remaining tails use the generated body. This reduces opportunities for preemption during each short prefix. It changes no disc data and requires no offline asset conversion. Local sources are `prepare_walks.py`, `src/walks.h` and generated private `src/private_walks.cpp`.

## Reference implementation and provenance

| Reference | What the comparison established |
| --- | --- |
| Local VitaSX2-NG, 51efeb4c8c93702f27f68e2e755e07409a848a28 | GSDeviceGXM RenderHW, StageAndDraw and QueueTextureReadback implement real PS2 drawing. VitaGxmTexture owns format, storage and load/store state. GSRendererHW and GSTextureCache expect PCSX2 draw configs, local memory and cache ownership. This build reuses the actual compiled general TFX and PSM16 shaders, GXM depth/stencil storage strategy and the existing adapted context, memory and patcher. VitaSX2's separately gated persistent render-store experiment records a prior corruption/regression. |
| VitaStation2, 06ea2c1e4e7c38357a6eb4dc7efb83b7087792b3 | The inspected Play!-based GS and vitaGL device implement batching, render-target pools, cached textures, dirty-block synchronization and explicit readback barriers. Adopting that front end would also import its GS state and memory ownership. Its repository root carries BSD-2-Clause, copyright 2026 VitaPS2 contributors. No source from this project was imported. [Hardware implementation](https://github.com/Troy-Stokoe/Ps-vita-ps2-emu/blob/06ea2c1e4e7c38357a6eb4dc7efb83b7087792b3/src/gs/hw/GSH_Hardware.cpp) · [License](https://github.com/Troy-Stokoe/Ps-vita-ps2-emu/blob/06ea2c1e4e7c38357a6eb4dc7efb83b7087792b3/LICENSE) |
| Recovered REO and PS2Recomp | REO 1.0.21-rc1 and its matching Dependency-Sources supply the software GS, model mappings, generated call conventions and existing VU implementations. The desktop parallel GS backend is coupled to its Vulkan device and resident capture interface. X-B02 keeps its own native GS worker. |

The TFX shader sources under `../../upstream/vitasx2/pcsx2/vita/gxm/shaders` identify the PCSX2 Dev Team, 2002–2026, and GPL-3.0-or-later. The local compiled inputs are under `../../build/shacc-full.OvtUpW/compiled-gxp`. The retained `COPYING.GPLv3`, existing VitaSX2-NG helper notices and `../../X-B02-final-sync/PROVENANCE.md` give the component notices. This is a private incremental build using extracted retail materials. All derived sources and binaries stay local.

## Reproduction and handoff

From this directory with the prepared private kit, run `python3 build.py`, then `python3 verify.py`. The build uses two compiler workers and the existing game archive. It replaces six ARM objects and keeps the baseline runtime, pad objects, VU registration, recovered prebuilt dependencies and original game compilation. `verify.py` checks the final SFO, SELF, ARM symbols, seven shader payloads and the known 00.07–00.12 VPK hashes.

The completed build and artifact checks are in `logs/00.13-build.txt` and `logs/verified.txt`. Both scalar and four-lane host runs passed 96 triangle VRAM comparisons, 768 randomized sprite cases, 256 blend selectors and the mixed-state TFX resolve/replay tests. The walk comparison passed 198 calls and processed 26,142 accelerated records. Four controller/retail-dispatch fixture configurations passed. Results are in `logs/replay-scalar.txt`, `logs/replay-lanes.txt`, `logs/walk-differential.txt` and `logs/retail-progression.txt`.

Run `sh checks/run_raster.sh`, `python3 checks/check_walks.py` and `python3 checks/check_progression.py` for host validation. Graphics checks exercise the actual routing, cache, packing and swizzled resolver, using modeled device outputs. The mixed-state TFX fixture uses the software reference to generate fragment results. Actual shader execution, placement and hardware performance require the device. The retail-instruction fixtures cover controller/menu edges and a separately seeded offline task handoff. The recorded 00.12 physical run is the progression baseline.

For the next integration change, use the scene histogram and rejected-triangle counts from the first geometry-heavy run. If TFX coverage is high and seed/wait/resolve dominate, extend dirty page ownership across GS packets and materialize only on actual CPU reads, transfers, aliases or scanout. If the batch/test/format gates dominate, use the measured leading state to widen eligibility first. Both changes can be checked against the serial VRAM reference.
