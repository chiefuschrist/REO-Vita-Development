# Research index

Canonical entry point for reusable research. Use [research/TEMPLATE.md](research/TEMPLATE.md). Entries below identify existing evidence, not newly completed research.

| Area | Current evidence | Open question |
|---|---|---|
| Vita stock threading | [Project status](PROJECT_STATUS.md), [evidence summaries](EVIDENCE-SUMMARIES.md), diagnostics/cpp-threads/ | Integrated runtime scheduling |
| GS queue and synchronization | diagnostics/gs-worker/, diagnostics/gs-queue-budget/ | Queue admission, ownership and DMA completion ordering |
| Guest IRQ and pacing | diagnostics/guest-pacing/, diagnostics/runtime-memory/, diagnostics/guest-byte-pressure/ | Stock 00.17 characterization; actual byte-pressure stalls |
| ARM ABI and NEON | [SSE2NEON patch record](patches/sse2neon/README.md), imported headers, alignment patches | Integrated ABI coverage |
| Recompilation and dependencies | [Upstream identities](upstream/README.md), [provenance](PROVENANCE.tsv) | Runtime linkage, VU coverage and reproducibility |
| Hardware rendering / retail | [Roadmap](ROADMAP.md) | Native GPU completion/readback, integrated boot and gameplay |
| X-C01 experimental rendering | [2026-12-09 source review and aggregate telemetry](research/2026-12-09-xc01-native-rendering.md) (investigating; base `b0e3db1`) | Sprite path qualification, GS coherency, resource lifetime, resident geometry and pose identity; no integration or physical qualification |

The 00.17 host result is characterization of a bounded stall, not a fix. Several diagnostics are incomplete in GitHub and must be researched/tested in the preserved local workspace. Consult publication decisions before moving any evidence.

Add new research records under research/ with a descriptive topic name, date, status, revision and a link here. Mark superseded records rather than silently deleting them.
