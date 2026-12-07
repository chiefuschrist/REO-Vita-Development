# Source and notice coverage

This snapshot includes no runtime binaries or retail materials.

- The imported H1 PS2Recomp headers match the supplied dependency archive. The alignment patches modify the SIMD context layout for ARM. Preserve the archived headers' notices and the supplied GPLv3 text. The dependency archive metadata declares base c46d1c7d8ab00fbfa18d2c1f764c559e4e5dc78f and rootRevision 54e1a9f4b6a8a234d3af21f10eb56be41b7fea1e. The 00.10/00.11 alignment work was recorded in the local Codex development session. Later diagnostic copies retain their separate provenance.
- The guest pacing and runtime memory fixture patches adapt REO 1.0.21-rc1's gs_dispatch_pace_check source. That archive grants GPL-3.0-only for fork contributions and preserves the MIT grant for upstream REO by sp00nz. The byte-pressure fixture adapts the same IRQ/MMIO setup. Preserve both notices. The patch diffs and original SHA-1 commits document the modifications.
- The SSE2NEON allocator patch modifies DLTcollab/sse2neon v1.8.0, commit 3cf69760cc6fdc45a5d70f0d42a8f079489f9867. The pinned MIT notice accompanies the patch. This supplies no license for other components.
- Locally authored C++ Threads and GS Worker harnesses were implemented in the recorded Codex development sessions. The GS harness calls the separately acquired PS2Recomp source and the Vita build uses the pinned patched SSE2NEON header.

The modified REO fixture material is offered under GPL-3.0-only with upstream MIT attribution retained where applicable. The modified PS2Recomp header copy remains under the supplied GPLv3 terms. The dated patch notices identify the changes, and the GS build copies its notice into the generated header. These terms apply to the corresponding modified source and incorporated upstream material.

The C++ Threads and GS Worker harnesses are locally authored. This notice records their origin and does not establish a separate project-wide redistribution grant. Confirm the owner's intended grant for original harness code before broader distribution. Upstream license conditions continue to apply to combined works.
