# Development roadmap

Milestone gates are provisional until reconciled with the existing Codex workspace.

1. **Repository migration:** inventory source, local changes, provenance, dependencies and logs; identify authoritative baseline; exclude proprietary inputs and outputs; establish clean Git history or safely preserve existing history.
2. **Reproducible builds:** record pinned toolchain/dependencies and commands; reproduce host tooling and Vita build; investigate the reported compilation stall with logs rather than assuming its cause.
3. **Runtime bring-up:** establish repeatable diagnostics and verify guest execution, timing, memory, and platform compatibility; separate emulator and physical Vita evidence.
4. **Subsystem validation:** test rendering, audio, input, storage and performance incrementally with controlled fixtures and legal local inputs.
5. **Gameplay validation:** define repeatable progression tests and regression criteria; record hardware results and unresolved limitations.

No stage is marked complete merely because its implementation was discussed or a binary was generated.
