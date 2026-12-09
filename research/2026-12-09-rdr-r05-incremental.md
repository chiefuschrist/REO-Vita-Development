# Research: RDR-R05 — Relocated cache and single-unit rebuild

- Status: native build gate passed; independent review and explicit rebuilt gameplay observation pending.
- Date: 2026-12-09; ChatGPT research, owner-operated local tests.
- Issue: #14; shared publication base: b0e3db1a5210b3939ef9d9cd9fa4963a68f906cd (not the private runtime revision).
- Scope: desktop validation for Vita; no separate PC port.
- Publication: sanitized summary; raw retail material, compiled artifacts and private evidence remain local.

## Question and source inventory
Can original worker reproduce a unit from reconstructed inputs without recompiling guest code? RC1 File #2 kit, LLVM-MinGW UCRT 20251216 (R01); tools/local_build/build_game.py, compile_game.py (cache key/compile_unit/archive/link), test_windows_compile.py (relocation and invalidation tests), compile-plan.json runtime91. Source reviewed from owner extracts; upstream synthetic tests not executed. Accessed 2026-12-09; exact upstream commit unverified.
## Findings
Owner ran RDR-10A-incremental.py in WSL, bundled Windows Python, four jobs. Isolated kit/objects/import copy; invalidated only runtime91 receipt; instrumented compile_game.run to reject unexpected portable -c commands. Allowed source reconstruction, PCH, resources, archives and linking. 2464 units, 2463 reused, one runtime91.pending.obj attempt, zero blocked units, exit 0. Original/new unit input fingerprint and object SHA-256 identical. Original compilation 2.1281937 s, rebuilt 2.3657226 s. Outer timer 82.547 s vs native 89.5517719 s disagree; unreconciled, exclude initial copying, not warm-iteration benchmark. Original executable unchanged; separate rebuilt executable produced. Detailed receipts and binary identities remain private.
## Alternatives and trade-offs
Reuse upstream stable path identities, source/header/toolchain fingerprints and object validation. Shared header fingerprint may invalidate many units; never bypass it. Initial reconstruction needed because launcher removed staged project. Preserve RDR-10A reconstructed baseline. Do not rerun build_game.build after editing staged sources (copies kit and reapplies recipes); use compile_game.compile_plan directly after verifying prerequisites. Guard is limited to observed command shape, not security boundary.
## Validation and continuity
A4 passed native build, no guest recompile, exact VU object, link, unchanged reference executable. R06 subsequently verifies rebuilt process/capture gate. No Vita change or hardware claim. First crossover needs independent reference, source provenance and appropriate device tests. Qwen unqualified. Stop at unexpected cache/scope/provenance discrepancy; no unguarded rebuild.
