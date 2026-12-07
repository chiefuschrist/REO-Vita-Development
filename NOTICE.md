# Source and notice coverage

This snapshot includes no runtime binaries or retail materials.

- The imported H1 PS2Recomp headers match the supplied dependency archive. The alignment patches modify the SIMD context layout for ARM. Preserve the archived headers' notices and the supplied GPLv3 text. The dependency archive metadata declares base c46d1c7d8ab00fbfa18d2c1f764c559e4e5dc78f and rootRevision 54e1a9f4b6a8a234d3af21f10eb56be41b7fea1e. The 00.10/00.11 alignment work was recorded in the local Codex development session. Later diagnostic copies retain their separate provenance.
- The guest pacing and runtime memory fixture patches adapt REO 1.0.21-rc1's gs_dispatch_pace_check source. That archive grants GPL-3.0-only for fork contributions and preserves the MIT grant for upstream REO by sp00nz. The byte-pressure fixture adapts the same IRQ/MMIO setup. Preserve both notices. The patch diffs and original SHA-1 commits document the modifications.
- The SSE2NEON allocator patch modifies DLTcollab/sse2neon v1.8.0, commit 3cf69760cc6fdc45a5d70f0d42a8f079489f9867. The pinned MIT notice accompanies the patch. This supplies no license for other components.
- Locally authored C++ Threads and GS Worker harnesses were implemented in the recorded Codex development sessions. The GS harness calls the separately acquired PS2Recomp source and the Vita build uses the pinned patched SSE2NEON header.
