# X-B02 00.10 hardware candidate

00.10 tests whether completing the initial system-data scan advances the retail boot scene. The 00.09 observations establish icon lookup, readable card text and continued DMA. They do not establish the last completed file operation or card UI phase. A physical run of 00.10 is pending.

## Install and run

1. Install `REO-X-B02-00.10.vpk` in VitaShell as an update to REOXRT001. Installation replaces the executable in that app slot. The historical VPKs remain available on the build host.
2. Keep the existing US File #2 data, including `SLUS_209.84`, under `ux0:data/REOXRT001/file2/data/`. Keep the same graphics and pacing flags as the 00.09 hardware run.
3. Copy the supplied zero-byte `no-save-boot.flag` to `ux0:data/REOXRT001/no-save-boot.flag`, then launch **REO X-B02 Retail**. The log should say `MC boot mode=no-save one-shot; both card slots absent`. No flag selects `MC boot mode=retail` for a comparison launch.
4. Watch for the first new retail screen and record elapsed time and input response. If an actual choice to continue without saving appears, select Yes with Left and confirm with Cross. At a subsequent intro or title prompt, try Start or Cross. These inputs follow the recovered File #2 desktop test.
5. Copy `ux0:data/REOXRT001/logs/retail-boot-xb02-00.10.txt` before relaunching. Every launch truncates this version's file. Remove the flag and relaunch to restore the normal card service and `ux0:data/REOXRT001/saves-file2`. Keep each run's log under a distinct host filename.

## Guest control flow

| Retail PC or address | Dependency |
| --- | --- |
| `0x1483C0` | Boot task reads stage at task+9 and countdown at task+10 (decimal). Jump table at 0x254F00. Stage 2 waits for its countdown, then calls 0x14EC60(0,0) at 0x1484D8. Stage 3 calls the card UI at 0x1484EC. |
| `0x14EC60` | Sets [0x303680] to the active card context, clears its 0xFC-byte header, establishes buffer pointers and records the two selection arguments at +0x20 and +0x1C. 0x14BE90 initializes the backend command to idle. |
| `0x14F100` | Copies input to context+8/+0xA/+0xC. Root byte +1 selects through 0x259C00. The initial 0/0 selection chooses root 1. At 0x14F360 it calls 0x153D20 with destination [+0xF0] and filename at 0x259BD0. |
| `0x153D20` | Opens MCICON2.BIN through 0x183CC8 until it gets a nonzero handle. 0x184808 supplies the sector count, 0x1843A0 submits the read, and 0x184948 reads the signed status byte at handle+1. Status 3 permits close at 0x183F50. The loader sets [+0x40] to 1 and stores the 0x14CF70 manifest result at [+0x28]. The UI registers draw callbacks 0x152970 and 0x152DE0. |
| `0x14F5F0` | Root 1 autoload state machine. Phase 0 sets phase byte [+2] to 1 and message [+0x2C] to 8, then calls 0x14C340(slot, buffer, 1) from 0x14F63C. |
| `0x14C340 / 0x14BEE0` | Scan start normally writes command 3 at 0x3032DC and pending result -1 at 0x303234. Each service tick uses the table at 0x2187E0 to dispatch command 3 to 0x14C400 with work area 0x303210. Suboperations include 0x14B360, 0x14B570 and 0x14B660. The backend itself can write -254 at 0x14C4A0..0x14C4A8. 0x14BF60/0x14BF30 return a finished command to idle. |
| `0x14CF30` | The retail poll loads [0x303234] and returns it. At 0x14F650, -1 keeps phase 1 active. At 0x14F678, -254 branches to 0x14F690. The game clears message 8, selects phase 4 and sets countdown 1. On the following tick 0x14FA00 decrements it and returns zero. |
| `0x14F5C0 / 0x1484F4` | The UI unregisters both draw callbacks and returns 0. The outer boot task calls 0x147AD0(7), sets a 20-tick countdown and advances to stage 4. Stage 6 invokes front-end data dispatcher 0x15CD70 using [0x3052A8]. Stages 7–11 are timed logos/notices in the recovered bootstrap. Stage 12 checks [0x300A68] and enters cleanup, including the call at 0x1487BC to 0x146470. Reaching stage 4 establishes departure from the card screen. Title and interactivity require a visible/input observation. |

Offsets in the body of the table prefixed with 0x are hexadecimal. Status -254 is a terminal **autoload result**. The card device has a separate absent-card response.

## What the flag changes

The wrapper saves each previously registered function, after generated registration and desktop overrides. The no-save substitution is armed by the 0/0 boot initialization from return address 0x1484E0. It applies once per process, on entry to 0x14C340 from 0x14F644. It checks that s0 equals the published context in main RAM, root/phase are 1/1, the message is 8, both selectors are zero, slot/buffer/mode match the guest call and the command is idle.

On a match it writes -254 to 0x303234, returns signed -254 in v0 and resumes at the original return address. The poll, cleanup, countdown and next scene execute in retail code. Skipping submission before the worker owns the request avoids leaving a pending semaphore or asynchronous write behind. If a guard fails, the saved implementation runs. The scan bypass alone is one-shot. Both card slots stay absent for the whole flagged process.

The existing desktop File2Workers and legacy MCSERV services receive two empty card roots in that mode. The desktop service reports absent slots, writes zero type/format/free values on info and rejects card file operations. Generic mc0 path translation points below the packaged read-only app0:eboot.bin. The flagged bootstrap skips save-directory creation. An unflagged run uses the normal 00.09 card setup.

## Reading the hardware log

- `MC icon` distinguishes a successful open, the read submission/return, status 3, close, and manifest return. `opens` counts open attempts, including unsuccessful ones. A source lookup by itself precedes these milestones.
- `MC no-save 0014c340`, `MC poll ... v0=-254`, `MC UI returned 0`, then `BOOT STATE ... stage=4` are successive evidence of submission bypass, result consumption, UI cleanup and boot advancement. A missing marker can also mean a nested call yielded and resumed at an internal PC. The subsequent stage/tick is stronger evidence.
- `MC samples` records boot/UI tick counts, last observed stage, countdown, packed root/phase, message, command/substep/result, scan starts and icon activity. A stage of -1, iconStatus of -1 before any poll, later of -1 or rootPhase of ffffffff can be initial sentinels. The heartbeat reads published observations; only guest hooks sample guest memory. Compare with existing VBlank handler, distinct image and DMA counters to separate guest UI progression from ongoing rendering and IRQ activity.
- The initial card service uses libmc2 request thread 0x12CA58. It waits at 0x12CA80 on the sem ID in [0x2755A4], dispatches request type [0x275084], writes result [0x275088] and signals the completion sem in [0x2755A8]. An idle request thread can legitimately block. File #2 worker 0x12E118 handles info and 0x12FF88 handles the type-14 stat wrapper. Bounded service breadcrumbs report worker returns, MCSERV replies and DBC socket creation. DBC class 1 is pad and class 2 is memory card.
- SleepThread at 0x114544 is reached via 0x185CD8. RA 0x185934 belongs to the CRI group-2 worker at 0x185890. RA 0x185A10 belongs to the CRI group-4 worker at 0x185970. The corresponding File #1 entries are 0x12AC90 and 0x12AD70. The hooks log each actual File #2 thread ID on first sight. These sleep sites belong to the regular CRI service cycle. PC 0x1DD6A0 belongs to the mode-2 queue update in 0x1DD670. Neither sample identifies the card result. No semaphore, event flag, clock or DMA completion was forced.
- If the icon read has started and status stays short of 3 as CRI workers run, investigate the ADX request and its completion writer. If the real scan remains pending in a flag-off run, use cmd, step, libmc2 worker results and UI phase to locate the first missing transition. If stage 4 is reached, use the stage-6 state byte and stage-12 handoff to locate the next boundary. The Vita pad bridge maps physical Left/Cross/Start and this build logs guest card-UI input edges. Hardware input acceptance remains to be tested.

## Source and validation

The original control flow was checked against the local user-owned SLUS_209.84 ELF and matching generated File #2 functions. See `logs/elf-summary.txt`. Desktop provenance is the prepared REO 1.0.21-rc1 tree under `X-B02/upstream/reference`, particularly `docs/FILE2_PORT.md`, `recomp/config/file2/file1_to_file2.json`, the CRI worker documentation, `recomp/overrides/reo_memory_card.h`, `runtime/memory_card/card_rpc.h` and `recomp/overrides/reo_hw_bridge.cpp`. The desktop previously reached character select via the no-save prompt and later supported folder-backed card operations. The one-shot Vita scan override is new experimental code.

The incremental recipe compiles four candidate translation units: `src/card_boot.cpp`, the versioned trace, the prepared bootstrap and the recovered hardware bridge. Only the card routing changes in `src/overrides/reo_memory_card.h`. The link uses the existing ARM game archive, overlays, runtime, 00.09 rasterizer and older compatible objects. Graphics flags and paths retain their existing behavior. All retail-derived inputs, listings and binaries stay local.

- `check_transition.py` executes the selected ELF instruction words on synthetic guest RAM starting after icon initialization. It models scan submission, the idle service tick, callback unregistration and transition side effects. The actual retail poll, branch, countdown, return and boot-stage instructions are executed. -254 removed both callbacks and advanced stage 3 to 4 on the next tick. -1 retained stage 3 and message 8 over two ticks.
- `check_hook.py` compiles the candidate hook against a host register and dispatch fixture. Six guard misses delegated. The matched flagged invocation published -254 once; a later invocation delegated. All unflagged invocations delegated.
- `check_absent.cpp` tested the recovered card service using empty roots for both ports and a fresh scratch directory. Card info returned absent and cleared its output, mutation commands failed, an invalid handle write failed and the directory stayed empty.
- `python3 build.py` and `python3 verify.py` reproduce the incremental link/package and validate the package using this prepared private kit. `logs/final-build.txt` and `logs/verified.txt` record the artifact and digest. The initial compile encountered a header ordering error while including the existing alarm instrumentation, corrected before the successful link. Host checks do not measure device timing, mounting or interactive behavior.
