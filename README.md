# REO Vita Development

Engineering workspace for bringing Resident Evil Outbreak File #2 to PS Vita. The baseline target is Vita 1000, ARMv7-A/Cortex-A9 with NEON, native GXM and a standard three-core fallback.

| Start here | Use it for |
| --- | --- |
| [Project status](PROJECT_STATUS.md) | Current checkpoints, what passed, and what still needs qualification |
| [Roadmap](ROADMAP.md) | Ordered engineering and evidence gates |
| [Research index](RESEARCH_INDEX.md) | Prior research, task handoffs and recovery procedure |
| [Reference ports](research/REFERENCE-PORTS.md) · [Artifact index](research/ARTIFACTS.md) | Compare projects and identify exact inputs or builds |
| [Development core](development-core/README.md) · [Workspace guide](development-core/WORKSPACES.md) | Toolchain policy, agent instructions and owner-local evidence |
| [Branch and draft review](development-core/BRANCHES.md) | Shared refs, proposed dispositions and preservation requirements |

## Where work belongs

`main` holds canonical documentation, reviewed diagnostics and approved engineering foundations. The selected foundation for permanent `experimental` is [the shared X-C01 00.01 checkpoint](https://github.com/chiefuschrist/REO-Vita-Development/commit/99f9b7e203c1eb00bfe449730a4ece1ea8606a3a). The [ref transition](development-core/BRANCHES.md) is pending authorization. Use scoped branches for tasks and reviews. Preserve numbered checkpoints at exact commits and package fingerprints. The [original REO-Vita repository](https://github.com/chiefuschrist/REO-Vita) is historical. This dashboard belongs to the active REO-Vita-Development repository.

The latest physically tested local runtime checkpoint is **X-INF02-R01 00.01** (REOINF201). It demonstrated CPU3 row-worker activity, with no established throughput gain. X-P02-R01 rejected asynchronous projection at host feasibility. The [evidence review](research/X-P02-R01.md) records its independently validated results and the separately retained launcher changes.

## Diagnostics

Run the standalone host C++ Threads diagnostic with CMake and a C++17 compiler.

```sh
cmake -S diagnostics/cpp-threads -B build/cpp-threads -DCMAKE_BUILD_TYPE=Release
cmake --build build/cpp-threads
build/cpp-threads/reo_cpp_threads
```

The GS Worker diagnostic requires matching [owner-supplied archives](upstream/README.md). Verify and extract them under `upstream/reference/<archive stem>/`, retaining the REO archive's inner directory.

```sh
cmake -S diagnostics/gs-worker -B build/gs-worker -DCMAKE_BUILD_TYPE=Release
cmake --build build/gs-worker --parallel 3
build/gs-worker/worker
```

For native diagnostics, set `VITASDK` and configure a fresh build directory with `-DCMAKE_TOOLCHAIN_FILE="$VITASDK/share/vita.toolchain.cmake"`. For GS Worker use the [pinned SSE2NEON revision and allocator patch](patches/sse2neon/README.md). Some historical diagnostics are partial snapshots. See [CI](CI.md), [notices](NOTICE.md) and [publication decisions](PUBLICATION-DECISIONS.tsv).
