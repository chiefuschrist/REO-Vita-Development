# Research-before-implementation and reuse-first policy · V1

Applies to humans and all AI agents, regardless of provider, model, coding client or execution environment. The owner defines the desired outcome; agents are responsible for investigating efficient ways to achieve it, including opportunities not explicitly mentioned in a prompt. This policy does not expand task scope, permissions, publication rights or spending authority.

## When research is required

Before substantial new implementations, architectural decisions, new dependencies, framework changes, toolchain changes or costly experiments, check whether the problem already has a suitable solution. Review the existing project, research index, prior decisions, relevant upstream implementations, maintained libraries, open standards, official documentation and credible technical research. Do not redo verified research without a concrete reason such as a changed version, requirement or contradictory evidence.

Routine reversible edits, established build procedures and well-understood small fixes need proportionate checks, not a mandatory exhaustive literature survey. If an urgent diagnostic must precede broader research, explain why and record the remaining uncertainty.

## Evaluate before adopting

Compare the simplest viable baseline with reuse, adaptation and custom implementation. Consider:

- Functional correctness, target-platform and toolchain compatibility, relevant version-specific limitations and integration effort.
- Licensing, provenance, redistribution rights, dependency security, permissions and private-data boundaries.
- Maintenance activity, release history, known issues, documentation, source quality and independent evidence; popularity is not verification.
- Reproducibility, test oracles, failure handling, reversibility, portability and long-term maintenance.
- Total engineering cost: human effort, context and token usage, model/API expenditure, build and execution time, memory and storage, recurring dependencies and expected rework.

Inspect relevant primary sources at pinned versions or commits when practical. Separate confirmed facts, measurements, hypotheses and unverified claims. A framework's published benchmark is not proof of suitability for our models or workloads. Do not execute untrusted upstream scripts or transfer restricted data as part of evaluation.

## Decide, validate and preserve

Prefer an existing verified solution when it meets requirements with lower total cost and acceptable risk. Adapt rather than replace a working baseline when sufficient. Develop custom infrastructure only for demonstrated gaps, incompatible requirements or a simpler justified solution. Preserve the original baseline; compare alternatives in an isolated experiment using controlled inputs, explicit acceptance criteria and reproducible commands. Do not adopt an unqualified dependency merely to avoid writing code.

If a materially better approach emerges, proactively explain the trade-off, expected benefit, evidence and risks before committing to the original approach. Continue low-risk reversible work within authorized scope; obtain owner decisions for significant architecture, new disclosure, spending, permissions or irreversible changes. If no suitable existing solution can be verified within a proportionate research budget, report the search limits and proceed with the simplest authorized approach. Do not indefinitely defer useful work.

Record substantial findings using [research/TEMPLATE.md](research/TEMPLATE.md), index them in the project research index, and document major decisions using [decisions/TEMPLATE.md](decisions/TEMPLATE.md). Include exact references, alternatives rejected, validation results and remaining limitations. Share only publication-eligible findings. Reuse generic knowledge across projects without copying private project materials.

## AI infrastructure and resource efficiency

Prefer established interoperable instruction formats, agent execution frameworks, tool protocols, evaluation harnesses and model gateways where they demonstrably meet requirements. Do not create a custom scheduler, router, protocol or execution engine without comparing existing alternatives. Keep provider-specific adapters separate from project requirements. Qualify actual model/client/environment combinations on representative workloads before delegation. Measure accepted-task correctness, attempts, failures, elapsed time, context usage and actual costs where available; do not invent missing measurements. Use stronger models or independent review when justified by task risk or repeated failure, without unauthorized paid escalation.

Keep detailed AI infrastructure evaluation and runtime configurations in the separate AI Development Core. Project repositories retain the task contract, acceptance criteria and relevant evidence. This policy is a manual engineering standard, not an automated dispatcher or enforcement mechanism.

## Review checkpoint

For consequential work, the handoff must make clear what prior work was checked, the selected approach and why, the smallest useful validation, any remaining uncertainty, and the reason for custom implementation if applicable. A reviewer may request more evidence before approval. Research depth must be proportionate to the decision's cost, risk and reversibility.
