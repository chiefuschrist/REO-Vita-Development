# RDR desktop validation

The staged records belong to the same [desktop validation workstream](https://github.com/chiefuschrist/REO-Vita-Development/issues/14). They support File #2 Vita development through desktop comparison. The local runtime and build artifacts have their own identities.

| Stage | Evidence | Result to carry forward |
| --- | --- | --- |
| R01 | [Reference feasibility](2026-12-09-rdr-r01-reference.md) | Establish exact desktop reference provenance. |
| R02 | [Telemetry and rendering routes](2026-12-09-rdr-r02-telemetry.md) | Capture comparable execution paths before attributing speed. |
| R03 | [Source and reusable oracles](2026-12-09-rdr-r03-source-oracles.md) | Preserve the original checker and identify where independent oracles are still needed. |
| R04 | [Independent relink](2026-12-09-rdr-r04-relink.md) | Link-only relink and paired manual smoke. Audio and deterministic parity are open. |
| R05 | [Incremental rebuild](2026-12-09-rdr-r05-incremental.md) | 2463/2464 cache reuse and byte-identical runtime91 in the recorded run. |
| R06 | [Capture and replay](2026-12-09-rdr-r06-capture-replay.md) | Full table 64/64. Default-table gate failed with count unknown at this stage. |
| R07 | [Later rendering disposition](https://github.com/chiefuschrist/REO-Vita-Development/blob/41a5814e8fe7dde3fa69e0f1e515c37917b9c6ad/research/2026-12-09-xc01-native-rendering.md) | 61/64 selected by default, three deliberate exclusions. Preserve R06's historical state. See [X-P02-R01](X-P02-R01.md) for the actual ARM factory identity cross-check and the proposed next investigation. |

The six stage files reproduce the sanitized source payload reviewed in draft PR 15 at `e5b3029d63511f57bf9b1f199c081e09cca7461e`. Raw captures, retail objects, generated code and executable outputs remain in the authorized local kit. Desktop execution and Vita gameplay are separate qualification gates.
