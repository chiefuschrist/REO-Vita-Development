# X-B02 00.11 opening-movie candidate

The 00.10 CPU-only hardware run reached the stage-12 handoff, searched BIN/1.DAT and BIN/6.DAT, entered the movie lookup region and continued presenting images while the screen stayed black. The last IPU raised-completion counts were 737 from-IPU and 1 to-IPU. Physical playback, release, and title entry on 00.11 remain to be tested.

## Hardware run

1. Install `REO-X-B02-00.11.vpk` with VitaShell as an update to REOXRT001. Preserve the existing extracted NTSC-U SLUS_209.84 data in `ux0:data/REOXRT001/file2/data/`.
2. For the first run, copy the three supplied zero-byte files `no-save-boot.flag`, `fast-boot.flag`, and `skip-intro-movie.flag` directly to `ux0:data/REOXRT001/`. Keep `gxm-raster.flag`, `gxm-present.flag`, and `sprite-reference.flag` absent. This selects CPU rendering/presentation with 00.09 native sprite acceleration and 00.10 no-save behavior. Other experimental flags can retain the settings from the successful CPU-only 00.10 run.
3. Launch **REO X-B02 Retail**. Allow the opening transition to run without pressing Start. At a visible title prompt, press and release Start once and record the resulting screen and input response.
4. Copy `ux0:data/REOXRT001/logs/retail-boot-xb02-00.11.txt` before each relaunch. The file is replaced at launch. Record the first new screen and elapsed time separately from state markers.
5. To compare GXM, repeat with the same three flags and add `gxm-raster.flag`. To inspect natural movie behavior independently, remove only `skip-intro-movie.flag` from the CPU-only configuration. Removing `fast-boot.flag` restores the original logo countdowns.

The expected log sequence includes `MC UI returned 0`, five `FAST boot stage` substitutions, the stage-12 handoff, and `MOVIE frontend` updates. Look for `MOVIE opening Start consumed` with v0=1 and latch=1, followed by `MOVIE retail release returned` with ownerAfter=0, `MOVIE opening completed` and title state `030100`. State `030100` identifies the title input phase in guest memory. Visible title graphics and a response to physical input are separate milestones. A nonzero collection of GIF/VIF completions or image submissions alone establishes neither.

## Boot stages

The stage table is at 0x254F00, indexed by task byte +9 in 0x1483C0. The neighboring byte +0xA is the countdown.

| Stage | Retail dispatch | Work |
| --- | --- | --- |
| 0 | 0x1483F8 | Startup check at 0x13C5D0, task/callback setup and alternate controller/status path. |
| 1 | 0x148484 | Wait on 0x148940, then begin the lead-in fade. |
| 2 | 0x1484C0 | Finish lead-in countdown and initialize card UI at 0x14EC60. |
| 3 | 0x1484EC | Drive 0x14F100 until completion. The 00.10 opt-in no-save branch remains available. |
| 4 | 0x14851C | Post-card countdown. |
| 5 | 0x148540 | Initialize front-end loading, clear handoff latch, select display state. |
| 6 | 0x148578 | Poll 0x15CD70. Advance when its actual result allows it. |
| 7–11 | 0x1485A8, 0x14860C, 0x148670, 0x1486D4, 0x148738 | Five timed logo/notice stages. Their normal path starts with 128 updates, calls the fade at 20 and transitions at zero. On entry from the immediate predecessor, fast boot substitutes 21 for exactly 128. The retail decrement still hits 20 and zero, executes each fade and updates the display selector. |
| 12 | 0x148788 | Wait for [0x300A68], remove boot callbacks, initialize defaults and schedule the front end. |

Each substitution logs the stage PC and both countdown values. In the host execution, stages 7–11 took 105 ticks instead of 640. The 535-tick saving applies to these five stages. Its duration in wall-clock seconds depends on the hardware workload.

## Opening and title ownership

- After 0x1487BC calls 0x146470 to initialize defaults, 0x143950 schedules overlay task 0x58D080 in slot 4. The outgoing task retires through 0x143790. 0x58D080 calls 0x58D0D0 for setup and 0x58D260 for updates. The front structure is published at [0x5B7D00].
- Overlay 1 function 0x58D3A0 dispatches to the opening task 0x59A280 or title task 0x599B80. The opening task calls overlay 0 function 0x397E90. It acquires the player, looks up `PS2opening.sfd` and passes the source into the original movie functions. 0x139F60 receives the companion `demo/opening.adx`. 0x3974A0 reports player readiness from work+0x80 when a handle exists. The task also has its original timeout.
- The desktop File #2 implementation demonstrates Start skips the opening in front state 0x020000. On Vita, the opt-in wrapper is active only for the first opening context observed in phase 0. It checks the active published context, front state 0x020000, latch zero and return address 0x59A410. The leaf at 0x599670 tests bit 0x8000 of the translated edge at front+0x52. The wrapper supplies that bit for this single leaf call and restores the old edge before returning. The leaf sets the guest latch at +0x5C. The title uses this same leaf from a different caller and receives normal input.
- The opening task recognizes the latch on its next tick at 0x59A3A0. When the timer exceeds 20 it calls 0x139B80 and 0x147AD0(7), then runs the phase-4 fade. At expiry it calls 0x139990 and 0x599E70. In movie-enabled mode the latter calls 0x396FE0. It invokes the live player's virtual methods at table offsets +0x1C and +0x14, clears the owner at [0x3036A0], and runs 0x395C50. Phase 5 finishes its countdown, runs 0x147BB0, then calls 0x599600 to clear the opening state/latch and select title subtask 1. The natural timeout also has a distinct busy check at 0x397500. No timeout, busy result, destructor, or resource owner is overwritten.
- The title task starts its own sequence through 0x599EC0 and its own `demo/file2_010.adx`. The title input phase is 0x030100. The original main-menu dispatcher is 0x58D470, with the desktop main-menu observation matching low state bits 0x0501. No title button is generated by the opening flag.

## Movie evidence to collect

The CPU IPU implementation and original libmpeg/Sofdec route are linked. It processes channel 4 compressed-input DMA and drains output through channel 3. 0x1C4758 initializes ring bookkeeping and creates a semaphore. 0x1C4DD0 waits on the ring semaphore at +0x40 and services compressed DMA. 0x128210/0x128258 are libmpeg picture entries. 0x1C5590 handles demux end-of-program and may append an end code. The presence of a lookup address or a raised interrupt does not indicate that one complete picture was decoded.

The recovered Windows parallel-GS movie backend is gated out of the Vita bootstrap. The optional movie capture observer is omitted. The existing raylib Vita audio adapter supplies no output device or stream callback. Decoder feeding, audio-derived timing and in-flight guest waits remain plausible explanations for the plateau. The 00.10 evidence does not select among them.

00.11 logs the first actual entries, calling thread/RA and synchronous returns for the selected functions. Heartbeat totals cover ring init/feed, both picture entries, end-of-program and release. Guest frontend ticks publish the current player handle/status, countdown, skip latch and raw Sofdec clock numerator/denominator from +0xF08/+0xF0C relative to [0x23F624], with a validity field. These are snapshots from the last task tick. An internal resume can finish a yielded function without going through its entry wrapper again. The state/cleanup markers therefore carry more weight than a difference between entry and synchronous-return totals.

If the opening never reaches the Start check, compare frontend phase 0/1, timer, handle, status, clock validity, feed/picture returns and existing IPU counters. If it reaches phase 4, look for the actual release return and the clearing of the owner. If opening completion is recorded and the screen stays black, investigate the title task's separate movie/readiness and display path.

## GXM recovery

The copy shader multiplies normalized vertex color by the sampled texture and writes through a UCHAR4 fragment output to an ABGR8 target. The specialized MODULATE route scales texture samples to 255, truncates the vertex/texel product divided by 128 and converts back to the output representation. Precision or conversion near a code boundary is consistent with 0x80FFFFFF becoming 0x7FFEFEFE. The 00.10 probe alone cannot identify the shader operation responsible. The existing shader binaries remain in use.

00.11 finishes the GPU scene and tests all five probes for **every draw in the batch** before any guest color or depth write. A mismatch discards the batch's GPU pixels, disables GXM raster submissions for the session and replays each draw once in submission order through the software framebuffer operations. The replay uses the captured color or decoded texels, integer pixel-center sampling for admitted scales and flips, and integer GS modulation. It retains alpha/depth/DATE, blending, masks and swizzled writes. A pending texture dependency can trigger a flush during admission, so admission checks the disabled state again after that flush. Subsequent draws take the existing 00.09 CPU routes. A null/failed GPU scene still latches the backend failure and stops the worker. The five probes are sparse sampling; unsampled discrepancies remain possible.

## Provenance and validation

00.11 compiles four candidate translation units, the rasterizer, boot/card hooks, movie hooks and trace. It links the existing ARM retail archive, registered overlays, 00.10 bootstrap/bridge and the compatible earlier runtime/display/VU/CPU objects. The original File #2 functions and data tables were checked against the local private ELF and overlay ELFs. Overlay hooks use the existing base, magic, ID and generated function for the specific overlay.

References include the local recovered REO 1.0.21-rc1 `docs/FILE2_PORT.md`, `docs/DIVERGENCES.md`, `reo_hw_bridge.cpp`, `reo_gpu_movie_boundary.h`, File #2 movie address map, PS2Recomp CPU IPU, and the existing VitaSX2-NG GXM/GXP integration at 51efeb4c8c93702f27f68e2e755e07409a848a28. The recovered desktop Start behavior informed the Vita hook. The original guest playback, input handling and teardown implement the transition. The 00.09 rasterizer and existing GXP payloads retain their prior provenance. All artifacts stay in the private local kit.

- `python3 checks/run_guest.py` compiled the actual candidate hooks with selected generated guest functions, checked their instruction comments against the private executable/overlay words, and executed both manual-input and automatic-input paths. External media, player methods, pad state, drawing and the clock environment were modeled. The run verified player ownership, ordered release callbacks, cleared handle, next title task, title prompt state and a separate manual Start. It exercised the five logo dispatches, both fade calls per transition as applicable, the pending card stage, post-card countdown and stage-12 latch wait. See `logs/guest-check.txt`.
- `sh checks/run_raster.sh` compared the entire 4 MiB guest VRAM with the CPU reference in scalar and host lane-model runs. Faults on the first or second draw in a batch exercised the precommit barrier, exact-once replay of overlapping blended draws, a clipped flipped/scaled texture, the reported one-level pixel mismatch and a subsequent dependent texture. The fatal scene-failure case left VRAM intact. See `logs/replay-scalar.txt` and `logs/replay-lanes.txt`.
- `python3 build.py` and `python3 verify.py` use the prepared private kit for the incremental build and package checks. `logs/final-build.txt` and `logs/verified.txt` record the artifact, size and checksum. Package validation checks metadata, embedded SELF, CRCs, ARM symbols, five existing shader payloads and the 00.07–00.10 VPK hashes.
