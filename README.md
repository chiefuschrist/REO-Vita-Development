# REO-Vita

Engineering diagnostics and evidence for native PS Vita bring-up targeting a stock Vita 1000, ARMv7-A and NEON. See [project status](PROJECT_STATUS.md), [roadmap](ROADMAP.md), and [third-party notices](NOTICE.md).

## Shared development repository

The private SHA-1 [REO-Vita-Development](https://github.com/chiefuschrist/REO-Vita-Development) repository is the designated shared development destination after owner-approved cutover. See [migration record](migration/SHA1-CUTOVER.md) for history, active issues and validation. The original SHA-256 repository remains a historical record, and the full private runtime workspace is separate. Do not push development to the historical repository after cutover.

## Clean build

Use CMake, a C++ compiler on an x86 host, and the installed VitaSDK for ARM builds. To build and run the standalone host C++ threading diagnostic:

```sh
cmake -S diagnostics/cpp-threads -B build/cpp-threads -DCMAKE_BUILD_TYPE=Release
cmake --build build/cpp-threads
build/cpp-threads/reo_cpp_threads
```

For the GS worker, obtain both original archives from the project owner through the existing authorized local distribution. Verify them against [source identities](upstream/README.md), then extract each into `upstream/reference/<archive stem>/`. Preserve the REO archive's inner directory. Run:

```sh
cmake -S diagnostics/gs-worker -B build/gs-worker -DCMAKE_BUILD_TYPE=Release
cmake --build build/gs-worker --parallel 3
build/gs-worker/worker
```

For Vita builds set `VITASDK` and use a fresh build directory with `-DCMAKE_TOOLCHAIN_FILE="$VITASDK/share/vita.toolchain.cmake"`. GS Worker also requires the local SSE2NEON header at the path checked by CMake. Acquire the exact [pinned revision and allocator patch](patches/sse2neon/README.md). The build uses the verified patch on a build-local copy of the runtime headers.

## Snapshot boundaries

The snapshot provides C++ Threads and GS Worker targets. Historical H0/H1/H2 source and the guest pacing, runtime memory, queue-budget and byte-pressure target definitions or support files remain in the local archive pending provenance clearance. Selected fixture and compatibility patches are retained with notices. They do not provide complete build targets. See [publication decisions](PUBLICATION-DECISIONS.tsv).
