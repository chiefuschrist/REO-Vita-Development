# X-C03 — scheduler research checkpoint · 2026-12-09
Status: reviewed research summary; proposed architecture; R04 not started. Owner-approved isolated documentation checkpoint, not a runtime candidate or merge approval.

## Start here (agent context budget)
1. Read root AGENTS.md, AI_WORKFLOW.md, ENGINEERING_POLICY.md and agents/CONTRACT.md at the assigned revision.
2. Read this page and [R04 task](../../tasks/X-C03-R04-QUALIFICATION.md). For the design contract read [ADR](../../decisions/X-C03-SCHEDULER.md).
3. Load only the needed supporting research: [reference ports](REFERENCE-PORTS.md), [Outbreak and CRI](OUTBREAK-RUNTIME.md), [hardware](HARDWARE-TELEMETRY.md), [evidence identities](EVIDENCE-MANIFEST.tsv).
4. Fetch narrow source ranges only when resolving a specific question. Do not load full archives into model context. Missing private material is a blocker only for a criterion requiring it; proceed with independent tasks. Do not repeat R01/R02 unless a contradiction or changed version justifies it.
5. Return the existing agent result contract with exact base/spec, evidence classes, failures and next action. No automatic escalation or paid calls.

## Baselines (immutable)
- Main documentation parent: b0e3db1a5210b3939ef9d9cd9fa4963a68f906cd
- X-B02 00.17: 38ba5f51f2877c52e6e20b21df685bd40d11e5c1 (tree d2d1fa382ee50ec4b6db85ff61168d2c15d3bfb6).
- X-C01 00.01: 99f9b7e203c1eb00bfe449730a4ece1ea8606a3a (tree ffdcb1ff5aec5a9e2b936cff9a7b6ca93b1c6d6d).
- X-C01 00.02: local side-test evidence, not synchronized or proven identical to original run. Do not use it as a controlled comparison. Clock settings unverified.
- Research branch is based on main, not a merge of the experimental branches. No source modifications here.

## Current findings
R01: ICO selectively uses fibers with native workers and inline carriers; Celosia instead uses a single coroutine executor. No isolated physical performance gain established.
R02A: Outbreak already has serialized ownership, priority admission, early wake accounting and blocking continuation preservation. Improve policy implementation without changing guest semantics.
R02B: CRI groups 2/4 dominate observed sleep-site increments; no per-thread contention attribution. Aggregate timers overlap.
R02C/D: File #2 outer loops, service-group adapters, sleep/exit boundaries verified at source level. Group 4 is a tentative first correctness candidate, not qualified for retail conversion. Callback closure and native waits unresolved.
R03: Proposed native-reference + optimized-native + selective dedicated-carrier design, shared policy. No implementation approved by this record.
R04: next — official API, pinned SDK, ABI/lifecycle and bounded performance qualification. Consolidate physical probes into one VPK, after approval.

## Blocking questions
- Exact installed VitaSDK SceFiber ABI/imports, runtime behavior, context stack alignment, stack budget and floating-point preservation.
- Guest execution TLS, parent-context lifetime, indirect CRI callbacks (common dispatcher), actual guest priorities, native blocking paths, active object provenance.
- Per-thread actual block/wake/admission latency; separate early wake consumption from real parking. Retain independent GS/IRQ progress.
- Effective CPU/GPU clocks must be verified for controlled runs; owner reports external plugin OC on 00.02 despite internal stock readouts.
- Cross-agent read/execute capability must be qualified, not assumed.

## Evidence boundary
Private inputs stay in owner-controlled storage. This checkpoint contains only independently authored technical summaries and fingerprints; no original disassembly, game code, VPKs, raw logs, credentials, machine-specific paths or archive members. Manifest identifies exact files for authorized local inspection. Archived copies remain required. This summary is not a replacement for source evidence; verify pinned source before implementation.
