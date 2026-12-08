# Source synchronization readiness

Prepared for review against experimental/x-b02 at 36b10768ab530111d5b3f46e3d5bcdb5a188cae3. The GitHub connector resolved the branch to that commit. This proposal adds a source directory alongside the branch's START_HERE.md. It was assembled in an independent local review index because the experimental workspace has no Git metadata, the local main repository lacks that commit, and shell Git could not resolve GitHub. The review index contains additions only. The GitHub branch has received no changes.

The main development checkout was inspected read-only. It has existing modifications in ROADMAP.md, STATUS.md and evidence/README.md, and untracked diagnostics, evidence and research. None are included. The separate VitaSX2 reference was clean at its recorded revision. The build's local and imports paths link into the main workspace. The private reproduction used the retained inputs read-only.

| Historical checkpoint | Actual retained source | Hardware or verification evidence |
|---|---|---|
| 00.04 | build.py and one modified runtime TU, represented against the prepared P0.8B base | Thread creation, guest entry and first original NOW LOADING |
| 00.05 | build.py and six source/header files for worker tracing, RPC, synchronization, CDVD and logging | Typewriter graphic and text reached naturally |
| 00.06 | build.py, check.py and three source files for registration, hotpaths and trace | NOW LOADING at 11.76 s, full typewriter at 107.15 s, memory-card text |
| 00.07 | build, verification and comparison scripts, 22 source/header files after local materialization | Physical run summarized in HANDOFF.md |

These are retained per-version overlays and exact-byte checks, not four historical Git commits or independent full source releases. Mixed upstream files use local base hashes, ordered line edits and output hashes. The GXM integration, including its embedded compiled shaders, is supplied locally by digest. No inferred earlier file contents have been inserted. The base directory contains the original offline adapter, CPU display adapter and a path-parameterized copy of the prepared build configuration. Local game build scripts record the original archive workflow. They assume private build intermediates.

The review set excludes complete third-party translation units, imported projects, BIOS, ELF/disc data, game-derived generated code, images and assets, VU/GXP byte arrays, VPKs, object files, static archives, SDKs, symlinks into the main workspace, unsanitized logs and machine-specific CMake caches. Hash manifests contain identifiers only. Hardware observations are operator-provided aggregate data. The applicable license information and remaining review questions are in PROVENANCE.md.

Agents with the shared source alone can review the original engineering, checkpoint edits, tests and performance evidence. To compile or inspect whole upstream functions they need the matching local-only dependencies. The verified route depends on configured host paths and retained objects. In particular, possessing a disc and the public VitaSX2 commit alone does not supply the prepared runtime or the adapted GXM wrapper. A portable from-scratch bootstrap and separate source/rights review of the GXM adapter are outstanding. A new agent should record its checkout commit, dependency pins and hardware mode when reporting findings.

## Verification

Using the prepared private kit, the separate incremental rebuild completed. The ARM ELF matched the hardware-tested file byte for byte (SHA256 15e95250a4b6568a7834f96399838b1a6160d3da0997afa52768180173642f11). The compressed SELF matched as well (16559edfe80f6597900ab9f34199033e0173bb644cb32ec31b2fee54dc3e0771). Both VPKs contained identical member names and contents; ZIP member timestamps differed. The rebuilt container SHA256 was 5fc5d23c2994d9da78b45b17aaaba95a3d198ca8e289a51ada93ab3454412f03. The original VPK retained its recorded hash.

All 32 retained files under the four versioned src directories matched their local originals after materialization, including the five withheld GXM files supplied privately. The 98 byte-copy/alpha and 240 quad-copy differential cases passed. Package CRCs, SFO, embedded SELF and linked symbol checks passed. The review index was checked for whitespace errors, binary files, symlinks, personal paths, common credential formats and embedded byte arrays. These checks supplement the explicit allowlist.

## Scope of the reproduction result

The matching ELF and eboot establish an **incremental rebuild with the prepared private kit** on the tested host. That kit supplies the compiled game archive, prior ARM objects, configured CMake graph, matching adapted dependency sources, GXM integration and toolchain. A fresh clone alone cannot reproduce the package. The final preparation added documentation and upstream notices; the build results above are from the previous synchronization audit.
