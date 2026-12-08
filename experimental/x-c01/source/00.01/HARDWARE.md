# X-C01 00.01 hardware test

Install **REO X-C01 Native** alongside X-B02. The first hardware question is whether a room or character vertex stream reaches GXM from a recognized mesh producer. An ordinary GXM qualification pass only establishes that the backend works.

1. Install `REO-X-C01-00.01.vpk` with VitaShell. Confirm title ID `REOXNR001`. Use the existing user-owned NTSC-U v1.05 files at `ux0:data/REOXRT001/file2/data/`, including `SLUS_209.84`, `0FLIST.DIR` and the extracted subdirectories.
2. Create `ux0:data/REOXNR001/`. Copy the **contents** of [hardware-flags](hardware-flags/) directly into it. The twelve empty files enable native meshes, GPU-first geometry, resident GXM, fast CPU geometry, direct display, early qualification, fast loading, fast boot, opening skip, no-save and performance reporting. Leave the clock and affinity settings at System, sprites at CPU native and textures at Retail.
3. Open **REO X-C01 Native**. Confirm **Renderer → Native mesh GXM**. Up/down selects a row, left/right changes the value, and Cross launches. For a short GXM startup check choose **Run → Qualify only**. For the actual test choose **Run → Retail**, with **Early GPU probe** enabled. The probe runs before retail initialization. Save its log before relaunch if it fails.
4. Press physical Start at the title. Use **Single Play → New Game**, then the same offline scenario and character used for X-B02. In the first room, attempt to turn, move and change rooms. Record visible room geometry, character pose, textures, missing effects and first successful movement. Keep at least 150 seconds after the first active gameplay update, including any plateau.
5. Copy `ux0:data/REOXNR001/logs/retail-xc01-00.01.txt` to a run-specific local filename before launching again. Choose **Renderer → GPU first** for the reference run and repeat the same route. Keep the other options fixed. Square saves a preset. On startup a valid saved preset takes priority over flag files. Triangle reloads the flags. Hold L+R at launch for CPU recovery. The private capture, log, config and writable save locations are under the X-C01 data directory. An older linked texture-copy object also reads the optional `ux0:data/REOXRT001/original-hotpaths.flag`; record whether it already exists when comparing results.

## Reading the first log

| Evidence | What it measures |
|---|---|
| `XC01 mode=1` and `published room/rigid/multi` | Native mode and successful offers of producer vertex streams. One game model may produce many streams. |
| `matched/missedStreams`, `TFX accepted bridge/packet` | Full-byte matches at the ordered GS consumer, followed by triangle counts admitted by TFX from a matched producer or a decoded packet. Packet-only admissions can rise with zero producer coverage. |
| `GXM calls/indexRefs/reused`, resident committed triangles and failure/replay counters | Draw calls returning success, logical index references considered on newly packed batches, saved vertex encodings, eventual commit or fallback. Correlate them over the same gameplay interval. |
| `assetHit/Miss`, `projectedHit/Miss`, `poseHit/Miss`, `savedPairs`, `immutableGPU hit/miss/insert` | Reuse of room input bytes, projected vertices, complete weighted kernels and immutable GPU buffers. Moving viewpoints or poses can drive misses. |
| `cpuLoopWallUs`, resident submit/wait/resolve, texture hits/uploads and GS work | Inclusive CPU-side mesh wall time by class, host submission and fence time, coherence and cache costs. These timers can overlap. |
| `admittedSimulationSteps619d30`, new presents, scenario gates and FIFO | Compute admitted steps/s and distinct submissions/s separately over matching wall-time intervals. Save the whole log to retain qualification, queue, error and fallback context. |

The portable A/B is **Native mesh GXM** versus **GPU first** inside this candidate. The separately installed X-B02 remains the hardware baseline. GS capture replay can exercise the packet and GPU routes without the VU producer. Live integrated gameplay is needed to measure producer coverage, game progression and physical control response.
