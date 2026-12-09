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

The 00.17 host result is characterization of a bounded stall, not a fix. Several diagnostics are incomplete in GitHub and must be researched/tested in the preserved local workspace. Consult publication decisions before moving any evidence.

Add new research records under research/ with a descriptive topic name, date, status, revision and a link here. Mark superseded records rather than silently deleting them.

## Desktop runtime validation (RDR; issue #14)

| Record | Current evidence | Remaining limitation |
|---|---|---|
| [RDR-R01](research/2026-12-09-rdr-r01-reference.md) | Windows reference functional | Exact upstream commit mapping |
| [RDR-R02](research/2026-12-09-rdr-r02-telemetry.md) | Instrumentation and renderer screening | Matched workload and causal attribution |
| [RDR-R03](research/2026-12-09-rdr-r03-source-oracles.md) | Source correspondence and reusable oracle | Actual VPK source binding; ARM qualification |
| [RDR-R04](research/2026-12-09-rdr-r04-relink.md) | Independent relink and paired gameplay smoke | Audio, deterministic equivalence |
| [RDR-R05](research/2026-12-09-rdr-r05-incremental.md) | 2463/2464 units reused; exact VU object | Warm iteration cost; explicit rebuilt gameplay observation |
| [RDR-R06](research/2026-12-09-rdr-r06-capture-replay.md) | 64/64 full-table comparisons; default selection FAIL | Per-image/entry eligibility, independent interpreter reference |

Desktop results do not establish physical Vita correctness or performance. Raw captures and generated inputs remain local. Coordinate with issues #9, #12 and #13.
