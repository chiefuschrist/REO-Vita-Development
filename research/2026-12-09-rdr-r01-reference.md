# Research: RDR-R01 — Reference runtime feasibility and provenance

- Status: verified within stated scope.
- Date: 2026-12-09; ChatGPT research, owner-operated local tests.
- Issue: #14; shared publication base: b0e3db1a5210b3939ef9d9cd9fa4963a68f906cd (not the private runtime revision).
- Scope: desktop validation for Vita; no separate PC port.
- Publication: sanitized summary; raw retail material, compiled artifacts and private evidence remain local.

## Question and source inventory
Reuse the matching existing REO desktop runtime rather than develop a PC port. Prior recovery: upstream/README.md; local RDR-00 preflight. REO v1.0.21-rc1 [release](https://github.com/Ninjacornix/reo/releases/tag/v1.0.21-rc1); docs/LOCAL_BUILDS.md, docs/BUILD_PERFORMANCE.md, tools/local_build/build_game.py. Local owner-reported SHA-256 identities:
- REO source archive: e9324668a08712576c11ee39f15a96ed928cbda46caf4babb68d3e18feccba72
- Dependency sources: a829de21db66a4cd238f05b08bcaa8027d8f13851db1bc2b6c8b73fa46133780
- Windows release: 5f2519a3a6f4299f10df698b1480cede286c0a141375007550c65fccebfcbb8a
- File #2 build kit: 019f0e832d92830f759846791acabd0d684688e5d775febd4b733863bf8d1ac4
- LLVM-MinGW UCRT 20251216 compiler driver: f1377bd9c4e35669930d0fb2ebdc51cac1d1f4ca16638c0ed0d77c113bc195d3 (verified match).
Accessed 2026-12-09. Exact upstream commit correspondence remains unresolved; release tag alone does not prove it. Preserve notices and local-only boundary.
## Findings
Windows x86-64 launcher imported the owned File #2 disc, compiled and reused a completed executable cache. Owner reported smooth gameplay and memory-card loading. Initial compilation approximately nine minutes (owner estimate). WSL ARM archive cannot link into x86-64. Native Linux game not qualified.
## Alternatives and recommendation
Use published kit and pinned compiler instead of a new PC runtime or full dependency rebuild. Preserve RDR-REF. Keep portable component tests usable on Mac/WSL when PC unavailable. New Linux full-game integration deferred until justified.
## Validation and continuity
Manual gameplay and RDR-R04 paired smoke support a provisional functional reference, not deterministic/audio/PS2 hardware parity. Same verified kit, private disc and isolated save copies; record identities and logs locally. RDR-R04 and R05 establish separate development linking and incremental compilation. No paid API or hardware changes required.
