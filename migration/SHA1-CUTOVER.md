# Shared repository SHA-1 migration · 2026-12-07

## Scope and reason

Original private repository: https://github.com/chiefuschrist/REO-Vita

Destination private repository: https://github.com/chiefuschrist/REO-Vita-Development

The original SHA-256 shared repository repeatedly failed Codex Cloud provisioning during authorization. A private SHA-1 control (TestTest) provisioned successfully. This is consistent with https://github.com/openai/codex/issues/65773; internal service logs were unavailable, so the exact cause is not independently proven. SHA-1 was selected for interoperability, not because SHA-256 is intrinsically unsuitable.

Original main: `cb825a3b4fcef5aec6254c6a520ef7707d4c0c9c72ae3b441498589811790c3d`

Converted main: `b873dfc623c8b244d8045b0d33bbd8b7b64723c3`

[Full 16-commit mapping](SHARED-COMMIT-MAP.tsv). This mapping covers the converted shared history only, not private runtime history or future commits.

## Preserved history and evidence

- Owner-provided Codex report: isolated conversion using Git fast-export/fast-import; 16 commits, six branch refs, 90 distinct blobs and 747 historical file entries matched in contents, modes, metadata and ordered ancestry. The backup restored six branches and five PR-head refs. Six signature headers were removed in conversion because payloads changed; original signatures are preserved in original Git objects and the local bundle. No tags, submodules or unsupported reachable entries reported.
- Independent GitHub review: 16 commit metadata/message matches, ordered parent graph and all six branch tips matched; 77 current file paths, sizes and modes matched, with selected critical file byte comparisons. This was not an independent exhaustive byte-level historical audit.
- Full local runtime, verified source bundle, marks, conversion report and previous backups remain owner-held. No private runtime material was added to the destination. Existing archive digests, external pins and historical evidence remain unchanged.
- Historical GitHub review records and CI logs are not imported as new PRs or new runs. Keep the original repository private and preserve it; do not delete or rewrite it. Hosted CI log retention follows GitHub settings; URLs are references, not permanent local backups.

## Historical pull requests

| Original review | Converted merge commit |
|---|---|
| [Original PR 1](https://github.com/chiefuschrist/REO-Vita/pull/1) | `3e985249961a6400b308beb2e91bfba0d7fc9a91` |
| [Original PR 2](https://github.com/chiefuschrist/REO-Vita/pull/2) | `bdaf95384065a870bbfd83eab5a92e56c68ea1e4` |
| [Original PR 3](https://github.com/chiefuschrist/REO-Vita/pull/3) | `d368ad01045c72816c11c8259c2d38a13912426d` |
| [Original PR 4](https://github.com/chiefuschrist/REO-Vita/pull/4) | `f3fed6519c209671d6c6bb04aebdb9f4d29d7a36` |
| [Original PR 5](https://github.com/chiefuschrist/REO-Vita/pull/5) | `b873dfc623c8b244d8045b0d33bbd8b7b64723c3` |

## Active backlog mapping

| Original issue | Destination issue |
|---|---|
| [Original 6](https://github.com/chiefuschrist/REO-Vita/issues/6) | [Destination 2](https://github.com/chiefuschrist/REO-Vita-Development/issues/2) |
| [Original 7](https://github.com/chiefuschrist/REO-Vita/issues/7) | [Destination 3](https://github.com/chiefuschrist/REO-Vita-Development/issues/3) |
| [Original 8](https://github.com/chiefuschrist/REO-Vita/issues/8) | [Destination 4](https://github.com/chiefuschrist/REO-Vita-Development/issues/4) |
| [Original 9](https://github.com/chiefuschrist/REO-Vita/issues/9) | [Destination 5](https://github.com/chiefuschrist/REO-Vita-Development/issues/5) |
| [Original 10](https://github.com/chiefuschrist/REO-Vita/issues/10) | [Destination 6](https://github.com/chiefuschrist/REO-Vita-Development/issues/6) |

All five were recreated with historical backlinks, equivalent shared base, and original constraints. No comments, labels, assignees or milestones existed on the originals. Reconcile current local progress and pin a current task base before assignment; migration is not execution authorization.

## Validation

Original successful hosted runs, with mapped revisions:

| Original run | Converted revision |
|---|---|
| [47784134361](https://github.com/chiefuschrist/REO-Vita/actions/runs/47784134361) | `961f24dd898376686eb3374e5279bcbfa7a4b2da` |
| [47784559393](https://github.com/chiefuschrist/REO-Vita/actions/runs/47784559393) | `f3fed6519c209671d6c6bb04aebdb9f4d29d7a36` |
| [47785133155](https://github.com/chiefuschrist/REO-Vita/actions/runs/47785133155) | `164d3a98dd6c46e3aa54fb9dabbbf67c98f32478` |
| [47785400861](https://github.com/chiefuschrist/REO-Vita/actions/runs/47785400861) | `b873dfc623c8b244d8045b0d33bbd8b7b64723c3` |

Destination:
- [Manual host checks](https://github.com/chiefuschrist/REO-Vita-Development/actions/runs/47792866822) passed at converted main.
- Owner-provided Codex Cloud report at converted main: Debian 13, Git 2.56.1, Python 3.12.14, CMake 3.28.4, GCC 14.2.0; full Git integrity, clean tracked/untracked working tree, 3/3 screening unit tests, zero screening findings, Release C++ Threads build, three 4/4 executions. Cloud provisioning and host checks passed; final persistent environment publication and revised start skill execution were not independently verified.
- [Policy PR CI](https://github.com/chiefuschrist/REO-Vita-Development/actions/runs/47795992773) and [post-merge CI](https://github.com/chiefuschrist/REO-Vita-Development/actions/runs/47797192770) passed, establishing PR and push screening on SHA-1. [Engineering policy](../ENGINEERING_POLICY.md) is now merged.
- No native VitaSDK, GS Worker cloud validation, physical tests or gameplay claims arise from this migration.

## Cutover checklist

After this migration record is reviewed, CI passes and the owner approves the merge and cutover:

1. Confirm destination remains private, expected main is reviewed, and the five migrated issues are present.
2. Use the destination for new shared work and configure Codex Cloud to use it. Verify the persistent published environment and refresh the project instructions at the actual checkout.
3. On each local execution node, inspect existing remotes, object format, ancestry, uncommitted changes and backups. Use a fresh shared clone or an explicitly verified separate remote. Never reset the private runtime workspace to the shared snapshot or merge its unrelated history indiscriminately.
4. Update external agent/client references to the destination; preserve local-only archives and previous baselines. Retain the original SHA-256 repository as a private historical archive, with owner-controlled GitHub archival after verification. Do not delete it. Keep TestTest as an optional compatibility control, not a development target.
5. Verify a bounded end-to-end agent task before unattended orchestration. Detailed framework/model qualification belongs in AI Development Core.

Rollback before cutover: retain the original repository and backups as-is; stop new destination publication if validation fails and reconcile differences. After cutover, use normal reviewed changes, not destructive history rewrites. No runtime changes are authorized by this record.
