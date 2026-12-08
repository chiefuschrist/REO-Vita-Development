# X-C03-R04-PROBE · standalone qualification 01.00

Issue #9. Base and specification are pinned to 6656a2d0bb54938422e54b8f8a1a4191e640ab18, tree 21c808d3736fa863a794721fa654c0698ef95b51. The owner authorized scoped local implementation, host validation and compilation/packaging. Independent review and separate owner approval are required for a physical test. The implementation has no game or renderer dependency.

## Evidence and design

| Question | Implementation and acceptance boundary |
|---|---|
| Who can run? | One carrier owns two stable, 128-byte-aligned SceFiber objects and stacks. Each reservation has 128 KiB of usable memory and 128-byte canaries at both ends. Only the carrier drives/finalizes fibers. External workers signal the carrier through kernel semaphores. No application mutex spans a park. |
| Which scheduling policy? | policy.hpp has one scheduling authority; oracle.hpp contains independently specified literal postconditions. A lower numerical priority wins at explicit dispatch, with no equal-priority preemption. The cases cover counted early wakes, blocked wake, independent suspension, external wake, cancellation, disposal and restart. Synthetic sleep/wake events are carried across a real nested fiber park on Vita. Administrative events run on the carrier. Rejected transitions and allocation failures are checked on the host. |
| Which ABI? | abi.S seeds and reads back r4–r8, r10, r11 and all of d8–d15 around both system calls. Tiny assembly tail thunks pass arguments to the actual imports without spilling the sentinel registers. The saved SP stays eight-byte aligned. The platform-specific r9, volatile registers, and FPSCR exception status are outside this test. The raw round-mode observation precedes explicit restoration. The adapter installs/saves logical identity and nested depth in carrier TLS at each boundary. The fiber checks its carrier ID, carrier TLS marker/address, nested local, SP and expected rounding mode. |
| What happens at exit? | Cancellation resumes a parked stack into a local C++ exception. Two RAII frames must unwind and the handler must exit before terminal return. The retired state prevents another run. Only a checked finalization permits reuse/free. Failure terminates the process with the still-live allocations retained. First and second slot allocation failures are injectable before initialization. There are no destructive misuse tests, deliberate overflow, migrations, GetSelf, direct fiber switches or optional context parameters. |
| What is measured? | After three complete oracle cycles, the same integer request/reply workload runs with two same-priority, same-core native threads using two semaphores, then with carrier/fiber run and return. Each backend warms up for 32 round trips and times 11 batches of 256; 2,816 measured round trips or 5,632 directional protocol handoffs. Median and nearest-rank p95 are **batch times**. A directional handoff is a protocol event; no hardware scheduler switch counter is available here. Raw batch samples, timer-call overhead, API-reported clocks, requested/effective affinity, CPU IDs, memory snapshots and stack estimates are logged. |
| What bounds a bad run? | All qualification loops have fixed counts. Semaphore waits and worker joins have deadlines. The main supervisor waits at most 45 seconds for the separate carrier, then writes its own partial file with the last phase and checkpoint before process exit. This avoids taking the carrier's log stream lock. An OS-wide hang or failed device storage can still prevent logging. |

Stack high-water is an estimate from a fill scan, including SDK initialization writes. An independent sample records actual SP depth. Clock reads sample the SDK API; external settings, continuous frequencies, thermal changes and actual retail behavior remain unmeasured. Benchmark order is fixed and raw results should be retained for repeated runs. A change in sampled clocks flags the timing comparison.

## Build and inspect

Use the verified isolated branch experimental/x-c03-fiber-qualification. From diagnostics/x-c03-fiber, use the existing SDK. The commands below place every generated path inside the scoped directory. The default build uses two jobs.

```sh
cmake -S . -B build/host -DCMAKE_BUILD_TYPE=Release
cmake --build build/host --parallel 2
ctest --test-dir build/host -V --timeout 30
cmake -S . -B build/san -DCMAKE_BUILD_TYPE=Debug -DCMAKE_CXX_FLAGS='-fsanitize=address,undefined -fno-omit-frame-pointer'
cmake --build build/san --parallel 2
ctest --test-dir build/san -V --timeout 30

export VITASDK="$(cd ../../../toolchain/vitasdk && pwd)"
export PATH="$VITASDK/bin:$PATH"
"$VITASDK/bin/arm-vita-eabi-g++" --version
shasum -a 256 "$VITASDK/arm-vita-eabi/include/psp2/fiber.h" "$VITASDK/arm-vita-eabi/lib/libSceFiber_stub.a" "$VITASDK/arm-vita-eabi/lib/libSceSysmodule_stub.a"
cmake -S . -B build/vita -DCMAKE_BUILD_TYPE=Release -DCMAKE_TOOLCHAIN_FILE="$VITASDK/share/vita.toolchain.cmake"
cmake --build build/vita --parallel 2 --verbose
python3 verify.py
```

The Release and ASan/UBSan host binaries check results independently of C assert configuration. Native compilation used arm-vita-eabi GCC 15.2.0, C++17 and -pthread at compile and link, with SceFiber_stub, SceSysmodule_stub and read-only ScePower queries. The linker warns that the installed SDK crtn.o lacks a GNU-stack note; our assembly emits the note. This SDK warning did not prevent native linking or safe-SELF packaging. Build tool versions, SDK hashes, exact invocations and inspection outputs are under evidence/. Local absolute workspace/tool paths in review logs are abbreviated. The linked ELF, VELF, SELF and VPK identities are in evidence/package.txt.

verify.py checks ZIP CRC, SFO identity, executable bytes, load/relocation segments and final import NIDs against the installed SDK database. The first inspection identified the four-byte module NID that vita-make-fself inserts at module-info offset 0x34. The verifier now independently derives that exact value from the input VELF and compares every segment byte. The original observation is recorded in evidence/verifier-note.txt.

## Owner test procedure after review and separate approval

1. Confirm the VPK size and SHA256 against evidence/package.txt. Install build/vita/X-C03-R04-PROBE.vpk with VitaShell. Its title ID is REOFIB001, unused in the pinned repository. No retail inputs or plugins are needed.
2. Use the ordinary stock system profile. Record externally observed settings if available. Launch **REO Fiber Qualification** once. It is a headless diagnostic that exits on completion or failure. The temporary same-core placement applies only to the test carrier and benchmark peer.
3. Preserve the complete run-specific log at ux0:data/REOFIB001/probe-*.txt and any matching .txt.supervisor file before relaunch. Preserve partial files after a timeout or crash. Compare the pin and run ID, three Q02–Q05 cycles with 27 checkpoints each, terminal/finalization results, both Q06 distributions, comparableClockSamples and the final status.
4. On failure, retain the first error, actual stage/checkpoint, preceding return codes and complete log. Defer timing comparison until correctness passes. This probe cannot establish retail integration safety or gameplay performance.

## Reuse and review

The CMake package follows the pinned diagnostics/cpp-threads build convention. The gated external-work and stop/restart invariants follow the intent of diagnostics/guest-pacing/fixture.patch. This probe's policy, fixed expectations, ABI assembly, stack adapter and tests are original. Pinned R04-Q01 research and the scheduler ADR informed use of a thin SceFiber adapter, conservative lifecycle and AAPCS32 register selection. The libco and Vita3K implementations were comparison references. No code from them, the retail runtime, or ICO was imported. The SDK and its stubs remain external build dependencies. The packager reference used to interpret the observed module-ID field is vitasdk/vita-toolchain, source blobs 4117db403748b35a703ab7d6c4cf9c1e4d84e09e and a5cc5c1c518da97e57d840c7de250f1d0ed04cc0.

For independent review, inspect the state table against the scheduler, the assembly boundary and terminal unwinding, all stack-release paths, supervision under a stuck carrier and the comparability of benchmark workloads. Device qualification, integrated runtime and gameplay remain separate evidence classes.

## Issue #9 review checkpoint

The base commit is 6656a2d0bb54938422e54b8f8a1a4191e640ab18. Its tree is 21c808d3736fa863a794721fa654c0698ef95b51. To identify this candidate, use the commit containing this checkpoint and its Git tree. The task and result JSON files preserve the original implementation-session permissions, HEAD and pre-commit publication status. Separate owner authorization covers publication of this diagnostic on experimental/x-c03-fiber-qualification.

The two native build transcripts contain selected compiler, linker and packaging lines. The source, tests and build definitions match the execution-session manifest byte for byte. The existing local VPK was rehashed during review preparation. Its identity and those of its three companion build artifacts match evidence/package.txt. The review commit contains their identifying measurements only.

| Reviewed paths relative to this directory | Provenance and private-branch disposition |
|---|---|
| .gitignore, CMakeLists.txt | Original build hygiene and diagnostic target using the existing cleared cpp-threads packaging convention. Included. |
| abi.S, vita.cpp | Original probe adapter and register harness using external VitaSDK declarations. Included. |
| host.cpp, oracle.hpp, policy.hpp, storage.hpp, verify.py | Original host tests, expected transitions, allocation policy and package inspection code. Included. |
| README.md, task.json, result.json | Project handoff, instantiated repository task and historical execution record. Included. |
| evidence/abi.txt | ARM attributes and disassembly of the three original assembly probe functions. Included. |
| evidence/host-config.txt, evidence/host-build.txt, evidence/host-test.txt, evidence/sanitizer.txt | Sanitized CMake and CTest records for the synthetic host probe. Included. |
| evidence/native-config.txt, evidence/native-build.txt, evidence/native-final.txt | Sanitized configuration and selected native tool invocations, warning and completion. Included. |
| evidence/preflight.txt, evidence/source.txt, evidence/package.txt, evidence/verifier-note.txt, evidence/SHA256SUMS.txt | Toolchain, source and artifact identities, verifier finding and reviewed file checksums. Included. |

The SDK, build directory, original unrestricted transcripts and packaged executable remain local. The next review gate is physical qualification, after independent source review and separate owner authorization.
