# Research index

## Recover existing research

1. Read [project status](PROJECT_STATUS.md), [roadmap](ROADMAP.md), and the assigned issue and handoff. Verify the actual repository, exact Git revision, candidate and permissions.
2. Search this index and `research/` by topic, task ID, project, version, commit or SHA-256. Search linked issues, draft PRs and the [preserved refs](development-core/BRANCHES.md) for superseding notes. Search the [local workspace inventory](development-core/WORKSPACES.md) and authorized handoffs when evidence was kept private.
3. Match identity before reusing a finding. Compare the full commit/blob or artifact SHA-256 and its version/build provenance. Separate observed source, host, native/package, physical and gameplay evidence. Record publication restrictions and any disagreement.
4. Record the exact prior records consulted, what they already answer, what was independently reconfirmed, and the question that remains. Continue the existing workstream when the input and question match. Repeat a qualified test only for a changed requirement, artifact, contradictory evidence or a specifically missing gate.
5. Use the [research template](research/TEMPLATE.md) and update this index with a pinned source and a disposition. Keep older records discoverable and raw evidence in its authorized location.

## Engineering knowledge

| Topic | Start here | Reuse boundary |
| --- | --- | --- |
| Stock threads, H0–H2, ARM ABI and NEON | [Evidence summaries](EVIDENCE-SUMMARIES.md), [SSE2NEON patch](patches/sse2neon/README.md), [C++ Threads](diagnostics/cpp-threads/) | Separate diagnostics and simulated CPU3 from integrated execution. |
| Guest IRQ, DMA admission, GS queue and resource constraints | [GS Worker](diagnostics/gs-worker/), [recovered stock byte pressure and GIF DMA research](research/GIF-DMA-ADMISSION.md), [resources](https://github.com/chiefuschrist/REO-Vita-Development/issues/4), [deferred pacing](https://github.com/chiefuschrist/REO-Vita-Development/issues/12) | 00.17 host and stock results are characterization. Restore missing diagnostic source only with provenance (issue 6). |
| H3 draw, completion, readback | [Recovered specification, PQ1/PQ2 and manifest](https://github.com/chiefuschrist/REO-Vita-Development/blob/7f1fc6fdcfa02e12b37c5d5fb4ae95a6833f662c/research/h3-recovery/README.md) | Use PQ2 for current recommendations. Recovered and reconstructed evidence have different identities. |
| X-C03 scheduler, Outbreak/CRI, R04 fiber | [Scheduler checkpoint](https://github.com/chiefuschrist/REO-Vita-Development/blob/f665e1cf6adad3ad9538bde4c4f5016bfe3a2dfd/research/x-c03/README.md), [R04 platform report](https://github.com/chiefuschrist/REO-Vita-Development/blob/6656a2d0bb54938422e54b8f8a1a4191e640ab18/research/x-c03/R04-Q01-PLATFORM.md), [probe package evidence](https://github.com/chiefuschrist/REO-Vita-Development/blob/1132316430b8dd7b41ce93ee9db97695976ea60c/diagnostics/x-c03-fiber/README.md) | Read stage-specific evidence and issue 9; keep runtime policy pending physical qualification. |
| XC01 coherency, native geometry and sprites | [Rendering and coherency record](https://github.com/chiefuschrist/REO-Vita-Development/blob/41a5814e8fe7dde3fa69e0f1e515c37917b9c6ad/research/2026-12-09-xc01-native-rendering.md), [X-S01](https://github.com/chiefuschrist/REO-Vita-Development/issues/13) | Covers R07 selection update and sprite census. Host attribution needs representative retail evidence. |
| X-C04 native media | [Opening media research](https://github.com/chiefuschrist/REO-Vita-Development/blob/5677cb20d988b9a6e594c8df44ee8fa183ebb3a2/research/2026-12-09-x-c04-native-media.md), [issue 16](https://github.com/chiefuschrist/REO-Vita-Development/issues/16) | Distinct from X-C04-R01 renderer screening. |
| RDR desktop runtime | [RDR stage index](research/RDR.md), [issue 14](https://github.com/chiefuschrist/REO-Vita-Development/issues/14) | Reuse exact reference, relink, cache and captures. Identify desktop and Vita evidence separately. |
| ICO / X-P01, INF02 physical, X-P02-R01 | [Reference ports](research/REFERENCE-PORTS.md), [performance evidence review](research/X-P02-R01.md), [artifact fingerprints](research/ARTIFACTS.md) | ICO static findings suggest questions. INF02 establishes CPU3 work placement. X-P02 stops at the host gate. |

For original dependencies use [upstream identities](upstream/README.md) and [provenance](PROVENANCE.tsv). For archived checkpoints and draft-dependent records see the [branch manifest](development-core/BRANCHES.md).
