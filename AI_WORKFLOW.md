# AI development coordination · V1

## Purpose and authority

GitHub is the shared source of reviewed project context. The full local runtime workspace and private evidence archive remain separate. The owner controls publication, spending, permissions, destructive actions, hardware configuration and merges. This document is a procedure, not an autonomous dispatcher or a grant of privileges.

## Roles (capability-based, not model-specific)

| Role | Typical assignment |
|---|---|
| Research / direction (ChatGPT or equivalent) | External source research, compare implementations, specifications, alternatives, acceptance criteria, independent review |
| Implementation (Codex or equivalent) | Complex changes, integration, debugging, toolchain work, regression execution |
| Bounded implementation (qualified local model + coding client) | Small source changes, tests, log triage, documentation and reproducible mechanical work |
| Owner | Approval gates, unavailable local data, physical testing and risk decisions |

Allocate by task risk, tool access, demonstrated model capability and cost. Local model qualification occurs separately; do not assume it can execute tools, fetch issues, or reliably edit code. Escalate on repeated failures, context loss, ambiguous requirements, concurrency/ABI changes, licensing uncertainty or lack of a test oracle. Do not spend paid API credits or send private data to another service without authorization.

## Task lifecycle

1. Read AGENTS.md, PROJECT_STATUS.md, ROADMAP.md and the relevant research index. Inspect actual refs, files and dependency availability; report discrepancies.
2. Define a GitHub issue with objective, scope, base revision, evidence, allowed paths, constraints and acceptance criteria. Use a task spec for complex work. One issue is the canonical task record; avoid duplicating long prompts.
3. Apply [ENGINEERING_POLICY.md](ENGINEERING_POLICY.md) before substantial implementation: check prior work, existing solutions and standards, compare reuse/adaptation/custom approaches, and establish evidence-based acceptance criteria. Research original sources at pinned revisions. Separate observations, hypotheses and decisions. Store eligible summaries in research/ and index them. Escalate significant design choices to an ADR.
4. Assign an agent a bounded scope, a known workspace/branch, explicit permissions, validation commands and stop conditions. The human or configured local tooling launches the agent; an issue is not automatic execution.
5. Agent implements locally, runs tests and returns a structured handoff. Push only approved eligible changes. No agent should merge its own work without owner authorization.
6. Reviewer examines diff, source evidence, regressions, provenance and remaining risks. Verify exact head and base before owner-approved merge.
7. Update the issue and milestone records; preserve historical evidence and add new research only when it materially improves continuity.

## Minimal instruction to an agent

Read AGENTS.md and AI_WORKFLOW.md at the checked-out revision. Work on issue #N at the pinned issue/spec revision using its allowed paths, acceptance criteria and stop conditions. Report missing inputs before acting outside scope. Do not push or merge unless separately authorized.

If issue access is unavailable, the operator supplies the issue text and pinned source excerpts locally. Never paste credentials or restricted raw evidence into cloud services.

## Handoff output

- Issue/spec identifier and revision; agent role/model when known; workspace and base/head SHAs.
- Task outcome: completed, partial, blocked or failed; files changed and why.
- Research references and decisions; assumptions and unresolved risks.
- Exact commands, toolchain/dependency identity, results, evidence class and sanitized artifact digests.
- Acceptance criteria pass/fail/not run; first actionable error; next smallest task.
- Publication disposition, push/merge approval status, and any requested owner action.

## Context and resource policy

Load only relevant files first, not the entire repository or archived data. Use short scoped prompts, targeted diffs and summaries with immutable references. Preserve exact errors and reproducible commands. Avoid repeating research by checking the index. Keep model/runtime settings and benchmark results in the separate AI environment project; never put secrets in Git. No automatic routing or paid-service calls are established by this document. See [CI.md](CI.md) for the independent host checks.

## Portable integration

Use [agents/CONTRACT.md](agents/CONTRACT.md) for versioned task and result records, capability checks, escalation and context boundaries. The [task](agents/task.example.json) and [result](agents/result.example.json) examples are illustrative, not live assignments or test evidence. See [REUSE.md](REUSE.md) for applying the infrastructure to another repository.
