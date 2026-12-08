# Agent handoff

The hardware-tested baseline is 00.07. On the operator's physical Vita it displayed the original typewriter and accessing-memory-card text. Title and interactive menus remain unconfirmed. The following is sanitized operator telemetry from one complete block at approximately 363 seconds.

| Measurement | Cumulative result |
|---|---:|
| New presentations | 71 |
| Software rasterization wall time | 309.985675 s |
| GIF processing including rasterization | 310.966047 s |
| GS worker CPU | 317.620036 s |
| Guest worker CPU | 35.008778 s |
| Presentation CPU | 11.693994 s |
| IRQ CPU | 21.087271 s |
| Contended / total acquisitions | 30,001 / 46,480 |
| VU executions in measured categories | 0 |
| Native quad copy | 463 calls, 1,085 µs, zero fallbacks |

Rasterization accounts for about 99.7% of timed GIF processing. The clocks overlap. Lock counts alone cannot establish the cause of a delay. The VU registrations saw no work in these counters. A static screen can legitimately reuse the same published frame for many heartbeats.

The build enters the retail ELF at 0x00100008, registers recompiled code and overlays, then reapplies the File #2 SIF/DTX and native overrides. The isolated runtime retains guest scheduling, interrupt delivery and software VRAM. See the reconstructed 00.07/src/ps2_runtime_vita.cpp for guest dispatch, Interrupt.cpp and Sync.cpp for delivery, and reo_override_vita.cpp for bindings. The handwritten 00.06/src/texture_hotpaths.cpp and 00.07/src/quad.cpp cover CPU-side memory operations.

Investigate the software worker's processGIFPacket and vertexKick in 00.07/src/ps2_gs_gpu.cpp, then GSRasterizer::drawPrimitive in the local PS2Recomp ps2xRuntime/src/lib/ps2_gs_rasterizer.cpp. Identify which primitive and GS state combinations consume the raster time on this screen. Compare those states to VitaSX2's GSDeviceGXM texture, blending, test, scissor and render-target paths and the recovered desktop GS routing. The current gxm_present.cpp takes a fully rasterized image. Moving a measured draw class to GXM requires preserving GS VRAM visibility, ordering, masked writes, readbacks and software fallback. Use the same milestone and telemetry deltas for comparisons. No 00.08 implementation is included.

### Default and deferred pacing evidence

The available 363-second block is an operator-supplied summary. The local evidence search did not locate a matched pair of raw 00.07 logs with confirmed launch flags. Its pacing mode is unverified. There is no measured default-versus-deferred speedup to report. For a later comparison, preserve the flag setting, milestone and elapsed interval alongside each log. Compare deltas in presentations, raster time and lock contention over the same visible phase. GIF time includes raster time.

### Future synthetic GS harness

A future standalone harness should feed authored GS register sequences, vertices and small procedural textures into the software reference and a candidate GXM raster path. Start with a solid sprite and a textured triangle, then exercise scissor edges, depth and alpha tests, blending, masked framebuffer writes, draw ordering and render-to-texture readback. Compare color and depth outputs at defined synchronization points, record the first differing pixel and draw state, and measure completed draw batches separately from presentation. The fixtures should require no disc, BIOS, retail captures or generated guest code. This is a development target. The synchronization package contains no harness implementation or performance result for it.
