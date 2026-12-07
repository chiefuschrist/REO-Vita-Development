# Agent instructions

## Objective
Investigate a reproducible native PS Vita port of Resident Evil Outbreak File #2 using independently developed code and legally usable dependencies. Treat retail game data as local-only.

## Development rules
- Read PROJECT_STATUS.md and ROADMAP.md before beginning. Verify the actual checked-out revision and local files; documentation is not evidence of successful builds.
- Preserve the latest verified baseline. Use a separate branch for each scoped change; avoid broad rewrites.
- Never commit retail disc images, extracted game assets, proprietary executables, credentials, generated retail recompilation outputs, or material without verified redistribution rights. Keep game inputs and derived proprietary material outside the repository. Review staged files and license provenance before committing. A private repository does not waive these requirements.
- Do not force-push, discard uncommitted work, overwrite a verified baseline, or fabricate test results.
- Record commands, toolchain versions, build identifiers, first actionable errors, and test outcomes. Distinguish host builds, Vita builds, emulator runs and physical hardware validation.
- Diagnose existing compilation/runtime failures before changing architecture. Prefer minimal, reversible changes with regression tests where feasible.
- Keep Windows/WSL and macOS instructions explicit. Document dependencies and exact upstream revisions.
- Update PROJECT_STATUS.md after a verified milestone; include next action, unresolved blockers and evidence locations. Do not include secrets or copyrighted raw data in logs.
- Use local AI for bounded tasks and Codex for complex integration/review when appropriate; independently validate generated code.

## Current boundary
This repository is being initialized. Do not assume it already contains the local Codex project or its build history. Migration requires an inventory and identification of the authoritative revision.
