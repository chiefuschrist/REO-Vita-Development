# X-B02 00.08 hardware candidate

00.08 inserts GXM drawing between retail GS primitive assembly and emulated framebuffer writes. GXM renders vertex pairs expanded into clipped triangle pairs on an offscreen surface. The software GS continues to own guest VRAM, transfers, interrupt behavior and scanout. The first hardware question is how much work reaches this route during the typewriter and memory-card sequence.

## Installation and comparison

1. Keep the 00.07 VPK on the host. Use VitaShell to install REO-X-B02-00.08.vpk as an update to REOXRT001. The installed app slot is shared with 00.07. Keep the extracted NTSC-U File #2 data at `ux0:data/REOXRT001/file2/data/`.
2. Create an empty `ux0:data/REOXRT001/gxm-raster.flag` and launch REO X-B02 Retail. A flag change takes effect on relaunch. With this flag, the GS worker owns GXM and scanout uses the CPU display path even if gxm-present.flag exists. For comparisons use the same pacing flags on both runs. Leave legacy-present.flag and gxm-present.flag absent.
3. Record elapsed time to NOW LOADING, the typewriter, readable memory-card text, first input response and any later screen. Compare colors, glyph edges, UV orientation and alpha against the baseline. If the app stops, retain the first failure line with the preceding aggregate block.
4. Copy `ux0:data/REOXRT001/logs/retail-boot-xb02-00.08.txt` before relaunch. It is truncated at launch. Remove gxm-raster.flag to run the same package with the CPU rasterizer. Reinstall the preserved 00.07 VPK to roll back the executable.

## Reading the evidence

The initial mode line records what was requested. A later GXM context-ready line indicates successful allocation. A positive **GS GPU committed solid/textured** count indicates a completed, spot-checked draw whose output was written into guest VRAM. A positive **gpuModulate** count indicates submission of the specialized TFX shader. Count distinct submissions and visible milestones separately.

| Metric | Interpretation |
| --- | --- |
| GS primitive | Assembled draws by PS2 PRIM type, including software draws. |
| GS fallback draws/pixels | First matching rejection reason. Pixel counts are clipped sprite areas where available. Other primitive types and the disabled mode count draws only. Fully clipped sprites have no pixels. |
| rasterGXM scenes, submitUs, finishUs | Completed scenes, CPU-side scene setup/uploads/commands, and wall time blocked in GXM completion. These are host measurements. |
| textureUploads, textureBytes, gpuModulate, tfxFallback | Source uploads and logical bytes, shader-modulated draws and draws using the CPU modulation recovery if the optional TFX program cannot be created. Flat draws use a constant white sampler. |
| targetReadbacks, commitUs, texDecodeUs | Completed scene surfaces read by the worker, elapsed time checking and committing those surfaces, and wall time gathering/decoding source texels. Times use the process monotonic wall clock. |
| Earlier performance and guest counters | GIF timing includes nested draws. A packet-end barrier can charge a deferred draw to GIF outside the primitive's raster timer. Neither sum of timers nor new-image count measures simulation FPS. |

## Coverage and ownership

- The route is entered in GSRasterizer::drawSprite after the existing offset, scissor, GS endpoint and preferred-display-source handling. Small sprites below 1,024 clipped pixels and rectangles exceeding 1,024 by 512 use the reference path.
- Flat sprites and eligible FST textured sprites can target CT32/CT24. Source formats include CT32, CT24, T4 and T8 with the reference TEXA/CLUT decoding. Each axis accepts a 1x, 2x, 4x or 8x destination-to-source scale. A GS linear-filter state is eligible only at 1:1 where the reference samples texel centers. Flipped endpoints and partial scissor coverage use UVs into a cropped, ascending-order source image.
- GXM handles triangle coverage and point sampling. TFX MODULATE with texture alpha uses the compiled VitaSX2 GS shader. Other supported TFX combinations use the reference integer combine on source texels before uploading. At commit, the reference software framebuffer arithmetic handles alpha tests, AFAIL, blending, PABE, FBA and bit masks. Plain writes use the same PS2 word-address swizzle directly.
- Points, lines, triangle lists/strips/fans, unsupported color targets, active per-pixel depth/DATE, STQ, other scaling/filtering and unsafe texture or palette feedback stay on the CPU. Indexed textures use a conservative existing texture/depth/palette disjointness proof which can reject otherwise legal cases.
- The GS worker batches up to 16 ordered rectangles in disjoint bands of a reusable linear target. It flushes before a new texture snapshot, unsupported draw, relevant state/VRAM barrier or packet end. Draws outside a packet commit immediately. Within a scene, textures, vertices and indices keep separate live slots. After sceGxmFinish the worker reads the uncached surface and commits covered words in guest order under the existing GS lock. CPU scanout, transfers and texture reads see authoritative software VRAM. Each new textured sprite stages fresh texels.
- Five probes per accepted sprite compare the GXM surface against expected source colors before committing that draw. An error in required setup, scene submission or probe comparison records a failure, stops the GS worker and triggers the existing host shutdown path. Probes cover a sample of output. They do not validate every GPU pixel. Process-owned graphics allocations live until exit.

## Why this subset

The local hardware summary locates the dominant time inside rasterization but has no measured PS2 primitive histogram. The software renderer explicitly recognizes a 640-by-448 textured, blended display copy, implements 1:1 FST sampling, and preserves distinct alias-sensitive paths. Its existing source makes these states tractable for a hybrid route. The local boot-gif analysis spans 5.151 seconds and reports 19 image transfers. It does not identify the dominant later primitive. The recovered desktop parallel_backend.cpp relies on Vulkan device submission, resident transfer readback and its own GS ownership. This candidate uses its ordering constraints as a reference and keeps the existing REO worker.

## Sources and incremental reproduction

| Local path relative to this directory | Role |
| --- | --- |
| src/ps2_gs_gpu.cpp, src/ps2_gs_rasterizer.cpp | 00.07 worker ownership and matching prepared PS2Recomp software GS with packet barriers and route insertion. The dependency release includes the GPLv3 license. |
| src/sprite_route.inc, src/sprite_batch.inc, src/xb_raster.h | 00.08 state selection, source decode, ordering, counters, reference probes and VRAM commit. |
| src/gxm_present.cpp, src/tfx_program.inc, src/copy_shader.h | Reuse of the 00.07 context/patcher and local VitaSX2-NG native graphics contracts. VitaSX2-NG commit 51efeb4c8c93702f27f68e2e755e07409a848a28. The memory/display helpers retain their 00.07 objects. The VitaSX2/PCSX2 sources carry GPL-3.0-or-later notices. |
| ../../upstream/vitasx2/pcsx2/vita/gxm/shaders/ | Corresponding Cg sources. Reused programs are vitasx2_present_v/f, vitasx2_copy_f, vitasx2_tfx_v and vitasx2_tfx_source_direct_modulate_f. The private build/shacc-full.OvtUpW directory under the workspace holds expanded sources and compiled GXP. logs/shaders.sha256 fingerprints the five compiled inputs. |
| src/retail_boot_trace.cpp, ../00.07/src/perf.cpp | Versioned hardware logging plus retained guest, worker, VU, GS and presentation counters. |
| checks/sprite_compare.cpp | Host full-VRAM differential check. Uses the candidate rasterizer with a nearest-sampling transport model. The retail archive and all shader payloads are excluded from this check. |

From this directory run `python3 build.py` then `python3 verify.py`. This is an incremental build requiring the prepared private kit, its original absolute CMake paths, retained 00.03–00.07 objects, generated ARM archive and local VitaSDK. Rerunning the script replaces this version's candidate products. Existing development and historical builds are inputs only. Packaging includes the SELF and SFO. Keep the VPK, retail inputs and adaptations local pending the separate sharing review. See the existing X-B02-final-sync/PROVENANCE.md for the wider license inventory.

## Validation and next change

The ARM compile/link/package and package verification are recorded under logs/. Host checks compare complete 4 MiB VRAM images across 17 synthetic states and exercise ordered batched commits, texture dependencies and failure injection. GXM execution, device memory headroom, frame quality, usable speed and title/menu progress require hardware evidence. The last physical baseline remains 00.07.

To repeat the host comparison from this directory with Apple Clang:

```sh
rt=$(ls -d ../upstream/reference/*Dependency*/PS2Recomp/ps2xRuntime)
clang++ -std=c++20 -O2 -include cmath -Ichecks/shim -I"$rt/include" checks/sprite_compare.cpp -o checks/sprite_compare
checks/sprite_compare
```

**Next integration target:** use the first matched hardware logs to choose between target residency and wider primitive coverage. If accepted pixel volume is substantial and decode/commit/fence time dominates, retain a CT32 target across consecutive compatible draws, track dirty GS pages and read back at the first intersecting CPU/texture/transfer dependency. If acceptance is low, use the fallback class and pixel counts to select the next state. In particular, check depth-tested sprites and textured triangles before investing in scanout or VU changes.
