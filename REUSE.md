# Reusable development infrastructure · V1

REO-Vita is the pilot. This guide describes a portable starter set, not a GitHub template repository that has already been created.

## Reusable components

- ENGINEERING_POLICY.md, AI_WORKFLOW.md, CONTRIBUTING.md, research/TEMPLATE.md, decisions/TEMPLATE.md, tasks/TEMPLATE.md
- agents/CONTRACT.md and illustrative JSON records
- .github/ISSUE_TEMPLATE/ and .github/pull_request_template.md
- scripts/repo_checks.py, scripts/test_repo_checks.py and CI.md as a screening starting point, subject to project-specific adaptation
- AGENTS.md, PROJECT_STATUS.md, ROADMAP.md and RESEARCH_INDEX.md as document roles, not verbatim REO-Vita content

## Bootstrap another private project

1. Owner creates a private repository and verifies access, object format, default branch and billing/Actions settings. No credentials or proprietary assets go into Git.
2. Inventory the source and preserve an independent local backup. Review provenance and redistribution scope before any upload; never copy an entire project archive blindly.
3. Preserve the research-before-implementation and reuse-first policy in ENGINEERING_POLICY.md and adapt the generic workflow documents and contracts; write new project-specific instructions, status, research index, roadmap, ignore rules and licensing notices. Replace REO-Vita examples, references and historical commit IDs.
4. Adapt screening exclusions and test fixtures to the new project. Audit possible false positives, permitted file types, dependency handling and privacy boundaries. Do not copy the Vita-specific host build commands into another project.
5. Install the smallest reproducible CI for that project's eligible source. Pin external actions, use least privilege, avoid secrets and set a time limit. Check actual runner compatibility and usage allowance.
6. Submit a scoped infrastructure PR, inspect its diff and actual CI outcomes, then obtain owner approval before merge. Create engineering issues and qualify a local agent with a low-risk task.

## Boundaries

The source, hardware evidence, research findings, license notices and retail-specific paths of REO-Vita are not generic infrastructure. Do not transfer those into unrelated repositories. Each project keeps its own evidence, history and legal boundaries. Reuse does not grant new redistribution permissions. A separate private starter/template repository may be created later if the owner wants one; this guide is sufficient to bootstrap manually.
