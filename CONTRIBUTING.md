# Engineering and repository workflow

Applies to humans and automated agents. See [AGENTS.md](AGENTS.md) for project-specific restrictions and [AI_WORKFLOW.md](AI_WORKFLOW.md) for handoffs.

## Branches and approvals

- main is the reviewed shared baseline, not necessarily the newest full private runtime workspace.
- Fetch and record origin/main and the task branch head before starting. Use an isolated branch from the appropriate verified base: research/<issue>-<slug>, feat/<issue>-<slug>, fix/<issue>-<slug>, or infra/<slug>. Use one scoped task per branch.
- Preserve local work and existing refs. Never force-push, rewrite shared history, delete branches, or change repository settings without explicit owner authorization.
- Local reversible edits and tests within the assigned task are allowed. Pushing requires owner authorization covering the branch and scope; merging requires separate explicit authorization for the reviewed PR and revision. Do not push directly to main.
- Before a push or merge, recheck remote refs, expected head, base, privacy, diff, and publication eligibility. If the base or head changed, stop and reconcile without rewriting approved history. Prefer a normal merge when integrating reviewed changes.
- Open a draft PR for review. Report actual checks and limitations; no check means not run. Do not mark ready or merge until applicable requirements are met and owner authorizes the operation.
- These rules are procedural. Server-side enforcement is not currently available; CI cannot by itself prevent an administrator from bypassing them.

## Review boundary

Inspect every newly reachable commit/blob, not just the tip. Stage explicit reviewed paths. Never upload retail inputs, generated proprietary code, unreviewed archives, restricted dependencies, raw sensitive logs or credentials. Preserve required upstream notices and source provenance. Do not assume a private repo or gitignore establishes redistribution rights. Use sanitized summaries and digests of archived evidence. Do not grant a project-wide license without owner approval.

## Research and reuse

Follow [ENGINEERING_POLICY.md](ENGINEERING_POLICY.md) for consequential changes. Record the alternatives considered, evidence and rationale for any custom implementation; keep routine work proportionate. Research does not authorize new dependencies, disclosure, paid calls or scope escalation.

## Validation

Record base and candidate revisions, environment, dependency hashes, commands, expected and actual results, and evidence paths. Classify tests as source inspection, host, native build/package, emulator, physical device, integrated runtime or gameplay. A successful characterization can confirm a defect, not fix it. Unavailable tests are blocked, not passed. Preserve prior baselines and avoid changing test oracles to hide failures.

For research, follow [research/TEMPLATE.md](research/TEMPLATE.md). Record significant architectural decisions with [decisions/TEMPLATE.md](decisions/TEMPLATE.md). Use [tasks/TEMPLATE.md](tasks/TEMPLATE.md) for scoped task specs when an issue alone is insufficient.
