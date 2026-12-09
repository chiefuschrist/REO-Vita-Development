# Project status · 2026-12-07

Target reported by the project owner: Vita 1000, firmware 3.74. The last stock GS worker run was 00.11 and passed 10/10. The latest stock runtime fixture is 00.15, following the 00.14 guest-pacing run. Stock 00.17 guest byte-pressure characterization is pending. Retail runtime execution and gameplay remain unvalidated.

| Stage | Evidence level | Result |
|---|---|---|
| P0.6D / H0 | Archived host comparison and owner-reported physical run with log | 4,575,494 host comparisons with zero failures against the software reference. Physical rendering-state arithmetic smoke passed 12/12. GPU rendering remains open. |
| P0.7A / H1 | Archived host and hardware logs | Physical CPU/ARM NEON diagnostic passed 38/38 with checksum 7456b674. Sequential 32 and 64 MiB allocations passed. The ABI size line printed literal zu fields. |
| P0.7B / H2 | Host simulations, native Release package and physical stock log | Simulated stock 32/32 and optional fourth core 43/43. After removing the unavailable explicit thread stub, the active diagnostic linked and produced a verified VPK. Stock hardware passed 32/32 with verified affinity on cores 0–2. |
| C++ Threads 00.09 | Owner-reported stock Vita run with native diagnostic log | Two live workers completed 32 generations and joined. The timed wait returned after 20,338 µs and reacquired the mutex. |
| GS Worker 00.10 | Owner-reported stock Vita component run | 9/9 reported. FIFO, drain, cancellation, join and new-session checks passed. The supplied package omitted the tenth check. |
| GS Worker 00.11 | Owner-reported stock Vita component run | 10/10 passed, including the 30 ms pre-stop drain observation followed by cancellation, join and restart. |

See the [evidence summaries](EVIDENCE-SUMMARIES.md), [H1 dependency record](patches/sse2neon/README.md), and [roadmap](ROADMAP.md).

## Takeover checkpoint

Both original archives are recovered. Their digests, the seven nested stage manifests and the archived H0/H1 packages match the recorded identities. The present H2 stock candidate is version 00.08, SHA-256 `ad953c9b10331004b42b656878099483e41c8342cf20816a1f875c0d67fc467f`. Fresh Mac host runs passed 32/32 and 43/43 in Release and under ASan/UBSan after a private logging variable rename. The stock hardware log confirms the H2 three-core path. Integrated runtime, GPU rendering and gameplay remain open.

[Source recovery](upstream/README.md) · [Archived test records](EVIDENCE-SUMMARIES.md)

## Repository layout

| Path | Role |
|---|---|
| imports/ | Selected historical source headers and manifests. Complete releases and raw results are in the private archive. |
| upstream/ | Verified original archive identities and provenance. |
| diagnostics/ | Active diagnostic work after review. Historical source stays under imports/. |
| port/ | Future integrated Vita runtime work using the recovered matching sources. |
| patches/ | Reviewable dependency changes with base revisions and validation. |
| EVIDENCE-SUMMARIES.md | Archived evidence identities and reviewed summaries. |
| build/ | Local generated outputs. |
| local/ | Private retail inputs and generated retail material, excluded from Git. |

## First local Git baseline

The initial local baseline commit is `63bfec4` (94 files). Its path list is preserved in the local workspace. It covers project instructions, active diagnostics, documentation, raw engineering evidence, patch records, migration manifests and the reviewed text members of the three diagnostic imports. Keep the release ZIPs, extracted upstream trees, local dependency checkout, build products and retail inputs on disk outside the commit.

## Stock C++ threading checkpoint

The C++ threading diagnostic passed 20 Mac Release runs and a sanitizer run. The stock ARM target linked with the SDK pthread implementation and produced a verified VPK. The physical stock log passed all four checks. Runtime integration remains open.

## GS worker component checkpoint

The recovered software GS queue passed 10/10 on the Mac across 20 Release runs and three ASan/UBSan runs. The stock 00.10 log passes nine of the ten planned checks; the packaged binary omits the pre-stop parked-target observation. The build required explicit R5900Context member alignment to restore the source-defined ABI. The candidate retains the runtime worker and queue implementation. The stock 00.11 log completes all ten checks. Later runtime fixture results are recorded below.

## Recovered development after GS Worker 00.11

- Stock 00.14 guest pacing records gated IRQ progress, cancellation and restart with zero failures. The matching VPK digest remains unresolved.
- Stock 00.15 records gated IRQ progress in three sessions and clean return. The raw log and memory audit are preserved locally.
- The 00.16 queue budget and 00.17 guest byte-pressure diagnostics characterize queue admission. Five final 00.17 host runs passed 46 characterization assertions each. In saturated observations, IRQ and unrelated guest progress stalled during the observation window. The next hardware check is to reproduce the byte-pressure experiment and record the exact VPK digest and result.

Earlier Windows/WSL and Mac compilation stalls recorded in GitHub's initialization status were historical reports. Future diagnosis should use a current build transcript. Gameplay validation remains open.

The snapshot carries evidence summaries. Raw stock logs and build transcripts are preserved in the local archive. No new physical tests were conducted for migration.

## Desktop validation checkpoint — 2026-12-09 (issue #14)

Separate from the historical Vita results above: owner-operated Windows/WSL reference and independently relinked RDR-DEV-0001 passed manual gameplay smoke (audio not tested). Link-only 1.243 s. RDR-10A reconstructed sources and reproduced the unchanged runtime91 object byte-for-byte, 2463/2464 units reused, no unexpected compile attempts. RDR-10B rebuilt executable exited normally and produced 64 structurally valid captures; explicit gameplay observation remains pending. RDR-10C full-table VU oracle passed 64/64 captured comparisons and selections; RDR-10D default table failed selection (coverage unknown; no reported output mismatch). No Vita promotion or physical performance claim. See [RDR research index](RESEARCH_INDEX.md#desktop-runtime-validation-rdr-issue-14). Preserve immutable baselines and local-only artifacts. Qwen remains unqualified; no unattended dispatch. Other active workstreams are not superseded by this checkpoint.
