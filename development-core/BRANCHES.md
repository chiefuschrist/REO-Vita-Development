# Branch disposition and preservation manifest

Audit date 2026-12-09. Repository `chiefuschrist/REO-Vita-Development`. The hosted refs and PRs were read through the GitHub connector. A second branch page was empty. The active repository is private, uses SHA-1, and has 17 branches. The top-level `experimental` branch is absent. Git cannot create it while branches under `experimental/` exist. The original hosted REO-Vita remains private and historical, with six branches, no open PRs and SHA-256 main `cb825a3b4fcef5aec6254c6a520ef7707d4c0c9c72ae3b441498589811790c3d`. All five historical feature refs are ancestors of its main. Leave that repository and its refs in place. Hosted archival was not applied. The private local REO-Vita runtime has a separate identity.

## Shared refs and exact dispositions

Each row names the branch under `refs/heads/`. Main comparisons use `b0e3db1a5210b3939ef9d9cd9fa4963a68f906cd`. Six feature heads have zero commits absent from main. X-C01 is five commits ahead of main and directly descends from X-B02. The scheduler line advances two commits to R04 and one more to fiber qualification. “Unique-to-main” counts are relative to main and may overlap another feature branch. All other ref changes are held for separate authorization.

| Branch | Exact observed head | Proposed disposition and evidence |
| --- | --- | --- |
| `codex/migration-remediation` | `fc855a1f31f57154f797f560b5700d96505ee420` | Retire after owner approval · Contained in main; migration follow-up and notice remediation retained there. |
| `codex/migration-review` | `ea42aae5f3bf70253724a47d4748b424f9a4c93f` | Retire after owner approval · Contained in main; initial migration review retained there. |
| `experimental/x-b02` | `38ba5f51f2877c52e6e20b21df685bd40d11e5c1` | Preserve and replace before the namespace transition. Four unique-to-main commits, all contained in X-C01. Issue 16 pins this baseline. The historical handoff still names the original branch. |
| `experimental/x-c01` | `99f9b7e203c1eb00bfe449730a4ece1ea8606a3a` | Preserve and replace before the namespace transition. Five unique-to-main commits, including 62 X-C01 paths over X-B02. Shared ancestor of the private A1-F, XC04 and INF02 lineage. Selected foundation for permanent `experimental`. |
| `experimental/x-c03-fiber-qualification` | `1132316430b8dd7b41ce93ee9db97695976ea60c` | Preserve and replace before the namespace transition. Four unique-to-main commits with standalone fiber qualification. Issue 9 records the physical pass and names the existing qualification branch. |
| `infra/agent-integration-v1` | `164d3a98dd6c46e3aa54fb9dabbbf67c98f32478` | Retire after owner approval · Contained in main; agent templates/contract and integration policy retained there. |
| `infra/automation-v1` | `961f24dd898376686eb3374e5279bcbfa7a4b2da` | Retire after owner approval · Contained in main; CI and automation guidance retained there. |
| `infra/development-v1` | `fba2feda1604fa4e9774c7f8cb845459aaa05abf` | Retire after owner approval · Contained in main; initial development workflow retained there. |
| `infra/research-reuse-first-v1` | `5b17303e9b24963e2517c970d03d93732b586fd6` | Retire after owner approval · Contained in main; research-first policy retained there. |
| `infra/sha1-cutover-v1` | `0ebf5c2d1a5ff3b235056563136bf34c5e027dca` | Keep pending PR 7 · One unique commit; mapping, retrospective and related README/CI/contract examples. Current operating docs supersede the cutover instructions. |
| `main` | `b0e3db1a5210b3939ef9d9cd9fa4963a68f906cd` | Keep protected · Canonical documentation and reviewed engineering foundation. |
| `research/x-c03-r04` | `6656a2d0bb54938422e54b8f8a1a4191e640ab18` | Keep. Three unique-to-main commits, contained in fiber qualification. The qualification task and issue 9 still name this ref. It does not conflict with `experimental`. |
| `research/x-c03-scheduler` | `f665e1cf6adad3ad9538bde4c4f5016bfe3a2dfd` | Keep pending PR 10 and issue 9 · One unique-to-main commit. Foundational scheduler, CRI, hardware and reference-port summaries, ADR and qualification task. Contained in R04 and fiber qualification. |
| `research/x-c04` | `5677cb20d988b9a6e594c8df44ee8fa183ebb3a2` | Keep · One unique commit; native media report, status, index and roadmap. Issue 16 remains active. Local XC04-R01 renderer screening is a different task. |
| `research/xc01-rendering-20261209` | `41a5814e8fe7dde3fa69e0f1e515c37917b9c6ad` | Keep pending PR 11 · Seventeen unique commits; two net paths. Cumulative rendering research, sprite/coherency work, R07 and three-core/pacing dependencies in issues 12 and 13. |
| `research/5-h3-recovery` | `7f1fc6fdcfa02e12b37c5d5fb4ae95a6833f662c` | Keep pending PR 8 · Two unique commits; H3/PQ1/PQ2, recovery manifest, Mac link notes, synthetic oracle and index. Issue 5 remains open. |
| `research/14-rdr-validation` | `e5b3029d63511f57bf9b1f199c081e09cca7461e` | Keep pending PR 15 · Nine unique commits; six RDR records and three overview updates. Six exact stage files included in the consolidation candidate. Issue 14 continues. |

## Dependency audit

Checked all 17 hosted trees, 252 distinct documentation, task, workflow and script blobs, six pull requests across open and closed states, open issues and the 26 available issue comments. The single hosted workflow, Host checks V1, targets main for pushes and PRs and accepts manual dispatch. All 24 returned hosted runs were completed. Only the historical merged PR 1 run used a branch among the six retirement candidates. No ChatGPT scheduled automations were returned. External webhooks, owner-side scheduled jobs and restricted branch-protection settings were outside the connector's visibility and require an owner check before any deletion.

- The six rows marked **Retire after owner approval** have no live dependency in the inspected scope. The migration commit map references exact hashes, which stay reachable from main. [Merged PR 1](https://github.com/chiefuschrist/REO-Vita-Development/pull/1) remains the historical PR for research-reuse policy.
- X-B02 still supplies the exact source baseline for [native media issue 16](https://github.com/chiefuschrist/REO-Vita-Development/issues/16). Current work must resolve its pinned SHA or the verified archive tag. The preserved X-B02 handoff's old branch instruction is historical.
- The [R04 probe task](https://github.com/chiefuschrist/REO-Vita-Development/blob/6656a2d0bb54938422e54b8f8a1a4191e640ab18/tasks/X-C03-R04-PROBE.md) and [issue 9](https://github.com/chiefuschrist/REO-Vita-Development/issues/9) retain the scheduler and probe chain. Direct any ongoing fiber-qualification checkout or task to the new qualification ref after it exists. Keep `research/x-c03-r04` and `research/x-c03-scheduler` in place.
- No open PR uses any of the three `experimental/*` names as head or base. The audited hosted repository has no existing archive tags or replacement branches. Local publication checkouts and workspaces with historical tracking refs stay preserved.

## Experimental namespace transition

All three old branch names must be vacated before the permanent ref can be created. Preserve the exact tips in the existing private repository first.

| Existing live ref | Exact commit | Preservation ref to create | Continuing destination |
| --- | --- | --- | --- |
| `refs/heads/experimental/x-b02` | `38ba5f51f2877c52e6e20b21df685bd40d11e5c1` | `refs/tags/archive/x-b02-00.17` | Archive tag for issue 16 and numbered build recipes |
| `refs/heads/experimental/x-c01` | `99f9b7e203c1eb00bfe449730a4ece1ea8606a3a` | `refs/tags/archive/x-c01-00.01` | `refs/heads/experimental` initialized at this exact commit |
| `refs/heads/experimental/x-c03-fiber-qualification` | `1132316430b8dd7b41ce93ee9db97695976ea60c` | `refs/tags/archive/x-c03-fiber-qualification` | `refs/heads/qualification/x-c03-fiber-qualification` initialized at this exact commit |

1. Obtain owner authorization for the ref transition. Refresh branch tips, rules, active tasks and PRs. Confirm all three expected tips, availability of new ref names, private visibility and owner-side automation or checkout dependencies.
2. Create the three archive tags and the replacement qualification branch. Read back their exact commit targets. Record replacement locations in active issue and checkout instructions and verify that ongoing work can resolve the existing checkpoint identities. Preserve historical issue comments and pinned URLs.
3. With explicit approval to retire the old names, retire only the three exact `experimental/*` refs in the table, then create `refs/heads/experimental` at the verified X-C01 tip. Verify both the hosted tip and its ancestry. If the new ref cannot be created, restore any removed old name from its verified tag while that name's namespace remains free. Keep protected and dirty workspaces intact. Use fresh authorized checkouts for the new tracking ref where old tracking refs cause a local namespace collision.
4. In a separate owner-approved cleanup, retire the six main-contained refs only after rechecking the exact expected tips and their reachability from main. Main is their preservation ref. Keep all other non-conflicting refs, including R04, until separately reviewed.
5. Keep original packages, raw evidence, ignored overlays and local publication workspaces as described in the [workspace guide](WORKSPACES.md). See the [project notices](../NOTICE.md) and [publication ledger](../PUBLICATION-DECISIONS.tsv) before reusing experimental source.

## Outstanding pull requests

All five PRs are open drafts targeting the audited main. Head-specific hosted workflow runs were reported successful by the connector; these are historical CI outcomes. No discussion comments were returned. Rescope or close only after separate owner approval.

| Draft | Exact head and changed paths | Disposition |
| --- | --- | --- |
| [7 · SHA-1 cutover](https://github.com/chiefuschrist/REO-Vita-Development/pull/7) | `0ebf5c2d1a5ff3b235056563136bf34c5e027dca`; 7 files | Keep historical mapping and audit. Review only the two migration records for archival reuse. README, CI and three agent records overlap current guidance. Update operational cutover guidance for the settled repository identity before any transition. No second format migration. |
| [8 · H3 recovery](https://github.com/chiefuschrist/REO-Vita-Development/pull/8) | `7f1fc6fdcfa02e12b37c5d5fb4ae95a6833f662c`; 8 files | Keep original recovery stack and standalone oracle for focused review. Consolidation replaces its index edit. Distinguish byte-exact recovery, reconstructed extracts and path-neutral PQ1. Preserve local shader and SDK evidence. |
| [10 · Scheduler checkpoint](https://github.com/chiefuschrist/REO-Vita-Development/pull/10) | `f665e1cf6adad3ad9538bde4c4f5016bfe3a2dfd`; 10 files | Preserve the scheduler proposal and raw-evidence manifest. Overview edits overlap consolidation. Review doc scope against R04 and fiber qualification before deciding whether to supersede this draft. Keep issue 9 and its exact task refs pinned. |
| [11 · XC01 rendering](https://github.com/chiefuschrist/REO-Vita-Development/pull/11) | `41a5814e8fe7dde3fa69e0f1e515c37917b9c6ad`; 2 files | Preserve the research record and issue pins. Consider a document-only review with the consolidation index in place. Retain the R07 update and exact references used by issues 12 and 13. |
| [15 · RDR desktop evidence](https://github.com/chiefuschrist/REO-Vita-Development/pull/15) | `e5b3029d63511f57bf9b1f199c081e09cca7461e`; 9 files | All six owner-cleared sanitized research files were reproduced byte-for-byte. Status, index and roadmap are reconciled in the consolidation. Once those exact files land with approval, propose closing the duplicate draft and keep issue 14 active. Raw desktop and retail material remains local. |

Shared issue 16 has no draft. The historical repository and AI Development Core had no open PRs in this audit. Sources are preserved at exact commits. Current claims and task boundaries are in [project status](../PROJECT_STATUS.md) and the [research index](../RESEARCH_INDEX.md).
