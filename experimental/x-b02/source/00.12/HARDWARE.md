# X-B02 00.12 controller and Single Play handoff

## Physical test

Install the local VPK with VitaShell as an update to REOXRT001. Keep SLUS_209.84 and the extracted data at `ux0:data/REOXRT001/file2/data/`. The historical local VPKs remain available.

1. Use the CPU-only 00.11 configuration. Place the empty `no-save-boot.flag`, `fast-boot.flag` and `skip-intro-movie.flag` in `ux0:data/REOXRT001/`. Leave `auto-title-start.flag`, `sprite-reference.flag`, `gxm-raster.flag`, `gxm-present.flag` and `defer-gs-pace.flag` absent.
2. At the blinking PRESS START BUTTON prompt, press and release physical Start once. At the main menu test one D-pad move and return to Single Play. Use Cross to confirm Single Play, New Game, a scenario and a character. Follow the game's partner/difficulty prompts. At a visible scenario screen, try the left stick and D-pad separately. Note the last visible screen that responds to input.
3. Save `ux0:data/REOXRT001/logs/retail-boot-xb02-00.12.txt` before any relaunch. The log is truncated at startup. Look for `PAD sample`, `PAD guest read`, `PAD frontend`, `PAD title accepted source=guest`, and main-menu state with low bits 0501. The earliest absent marker locates the next transport or guest-state problem. A submitted frame or scheduled task alone cannot establish a responsive menu.
4. If physical Start fails, repeat the same run with the empty `auto-title-start.flag` in the flag directory. Leave Start untouched. Look for `source=auto-title`, then test the D-pad and Cross. The diagnostic supplies no menu navigation. If title times out during the physical run, try physical Start on the attract screen or relaunch.

## Controller path

In the 00.11 ARM object the entire body of `reo::Input::update()` was `bx lr`. The recovered desktop implementation polls XInput/keyboard under Windows or GameController under macOS. Neither implementation was compiled for Vita. The class-1 DBCMAN feeder still ran and published controller-ready neutral records. The separate raylib compatibility adapter contained live Vita reads, but the retail File #2 feeder never called those functions. A window or additional presentation poll is unnecessary.

00.12 implements the recovered Input interface for Vita in `src/input.cpp`. The existing 16 ms DBCMAN thread polls positive `sceCtrl` history for port zero in analog mode. It orders up to eight device samples by timestamp, ignores previously seen samples and retains up to 64 distinct digital states. It republishes the oldest state until the game completes the matching 18-byte libpad2 read. First-port identity, caller and return size are checked. Repeated feeder polls and state/profile RPC queries cannot consume the transition. Analog sticks always use the latest sample. Loss of input or system interception neutralizes input. If the digital queue fills, the newest pending state is replaced so reports converge to the current hardware state. `coalesced` counts that loss. Extremely short activity between device samples can still be missed.

| Vita control | PS2 report |
| --- | --- |
| Start, Select, D-pad, Triangle, Circle, Cross, Square | Corresponding DS2 buttons |
| Vita L and R | L1 and R1 |
| Left and right sticks | Independent 8-bit X/Y for both sticks |
| L2/R2 and stick clicks | No bindings on the handheld in this candidate |

The recovered bridge produces the active-low button word, right/left sticks, twelve digital pressure bytes and profile 0x3FFFFFFF in alternating 128-byte records. The sequence is written last. A held button stays down across guest polls. Physical Start is wire 0xFFF7. DBCMAN function 0x8000131A and command 0x0101800C already return count 1 at +8, stable state 1 at +12 and result 0 at +0x20C. The request is decoded before clearing the possibly aliased reply. Only class 1 sockets start the pad feeder. No-save uses absent card roots and the existing one-shot card scan. It leaves controller sockets and RPC responses active.

| File #2 address | Role |
| --- | --- |
| 0x0012B280, 0x00134518 | Read stable state from updated record or query DBCMAN |
| 0x001E8510 → 0x0012B0D8 | Profile negotiation and successful report consumption at RA 0x001E8A84 |
| 0x001E7EF0, 0x001E7D00 | Invert wire bits, apply retail mapping tables and assemble current pad state |
| 0x001E10F0, 0x001E11F0, 0x0013C2C0 | Compute held/rising/falling masks and publish the title globals 0x300888/0x300880/0x300884 |
| 0x0013CB90 | Gameplay readiness requires mode 0x73 and mode word 1 |
| 0x0058D260 → 0x00599670 | Copy edge to front+0x52, check translated Start 0x8000, set latch at +0x5C |

The existing opening hook applies only at RA 0x0059A410. The optional title hook requires the first opening owner's completed retail transition, state 0x030100, the active front pointer, a clear latch and RA 0x00599D34. Both use the original non-yielding input leaf. Only its local edge is temporarily augmented and restored, and a genuine guest Start takes priority. A successful title acceptance disarms the automatic edge for the session.

## Offline and attract tasks

- Title handler 0x00599B80 fades, releases its player and calls 0x00599690 to clear the latch and select main menu 0x0058D470. In the main menu, low state 0x0501 accepts input and translated Cross 0x0010 confirms the cursor.
- The Single Play branch runs 0x0058DAA0 → 0x0059B170. Its New Game setup calls 0x0059B040 → 0x0059CA90. That dispatcher reads selection pointer [0x5B7D30], held/edge globals 0x300798/0x300790 and selection bytes +8/+9.
- Scenario handler 0x0059D130 writes the selected index to 0x2F51C6. Character handler 0x0059DFF0 stores the actor at 0x2F51C8. Subsequent selection branches include 0x005A0620 and 0x005A1B00. The latter writes the difficulty selection at 0x2F51C2. State transitions and action edges are bounded in the hardware log.
- Completion 0x0059D050 sets front+0x70. The offline handoff 0x0058DB60 → 0x00143980 requests overlay-2 task 0x006190C0 in scheduler slot 4. The new entry probe is keyed to overlay ID 3. Its first step invokes 0x00619120, and subsequent ticks invoke 0x006191B0. The marker proves guest task entry. Physical scenario loading, geometry, audio and playable controls remain open hardware questions.
- Attract states 0x000200, 0x010200, 0x020200 dispatch to 0x00599F20. Phase zero alternates PS2demo01.sfd and PS2demo02.sfd via 0x00397F70 and pairs them with demo/file2demo01.adx or demo/file2demo02.adx. Phase one waits for readiness or its timer. Phase two checks input and runs a frontend countdown independent of player ownership. A failed movie source lookup in 0x00397F70 calls release at 0x00398010. The 00.11 evidence does not establish that this particular failure occurred. The new release marker includes the caller. The attract timer and the CPU movie route retain their retail behavior. Playback on Vita remains unverified.

## Build and validation

Run `python3 build.py` and then `python3 verify.py` here using the prepared private kit. Four candidate translation units cover Vita input, DBCMAN reply telemetry, guest hooks and the versioned logger. The build reuses the 00.11 rasterizer and card hooks, earlier compatible ARM objects, existing GXP shaders and retail ARM archive. The non-destructive GXM validation fallback remains available.

The host runner `python3 checks/run_guest.py` uses the SDK button definitions, candidate input transport, bridge record and reply code, and generated functions checked against the local executable and overlay instruction words. It drives manual and automatic opening/title paths, tests concurrent physical Start precedence, and follows translated Cross into the real Single Play dispatcher. A separate fixture starts at selection completion and checks the actual task installation and entry. Device samples, media, asynchronous scheduling, analog math and scenario resources are modeled. This test does not demonstrate continuous navigation through character selection to a rendered room. Physical 00.12 results belong in a new device log.

References are the private REO 1.0.21-rc1 runtime/input/input.{h,cpp}, runtime/input/pad2_rumble.h, recomp/overrides/reo_hw_bridge.cpp, docs/FILE2_PORT.md, the installed VitaSDK ctrl headers and the prepared File #2 generated sources. No external input library or shader was added. See logs/guest-check.txt, logs/absent-card.txt, logs/baseline-input.txt, logs/final-build.txt and logs/verified.txt.
