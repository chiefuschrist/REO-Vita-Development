# Local dependency and sharing inventory

| Component | Pin and disposition |
|---|---|
| Shared branch | chiefuschrist/REO-Vita-Development, experimental/x-b02, documentation base 36b10768ab530111d5b3f46e3d5bcdb5a188cae3. |
| Main development reference | 61364262a05aa0bef3cabe93dc2dbb4b2bf030c2. The checkout also contains work in progress. Its commit alone cannot reproduce the ignored local build products. |
| Recovered REO | v1.0.21-rc1 release tree. Its NOTICE.md identifies original fork contributions as GPL-3.0-only, earlier REO code as MIT and component-specific exceptions. Retain LICENSE, NOTICE.md and LICENSES with any future approved redistribution. |
| PS2Recomp | Matching Dependency-Sources release. RC2-PATCHES.json reports base c46d1c7d8ab00fbfa18d2c1f764c559e4e5dc78f and rootRevision 54e1a9f4b6a8a234d3af21f10eb56be41b7fea1e. Apply the release patches. Its LICENSE is GPLv3. Edits reference exact local base hashes. |
| Prepared P0.8B and preflight | Start with the retained prepared runtime and the P0.6D, P0.7A and P0.7B imports. The P0.8B checksum catalog, prepared files and actual link inputs are fingerprinted. Running pristine prepare.py over the experimental tree can destroy adaptations. |
| VitaSX2-NG | shoui520/vitasx2 detached HEAD 51efeb4c8c93702f27f68e2e755e07409a848a28. VitaGxmDisplay and VitaGxmMemory identify GPL-3.0-or-later. gxm_present.cpp adapts GSDeviceGXM.cpp and embeds the local compiled present vertex and fragment GXP. All five 00.07 source/header files in this group are local-only, including the adapted wrapper. CPU mode still links them. Keep copyright headers, COPYING.GPLv3, modifications and corresponding shader inputs together when reviewing distribution obligations. Shader/tool provenance and combined-program distribution rights require separate review. |
| PS2Native | Reference checkout 888c9f793c303477ed2333964df78fdfcb4a54d0. No dependency on this checkout in the versioned link recipe. |
| VitaSDK | Local ARM hard-float GCC 15.2.0, pthread at compile and final link, NEON, Vita import stubs. configured-kit.json fingerprints six host tools and the ordered base object list. SDK and libraries stay local. |
| SSE2NEON | Patched copy under P0.7A, MIT notice. The local header hash distinguishes the adaptation. Only the one-line compatibility include and pragma are proposed here. |
| Additional recovered dependencies | ELFIO and rabbitizer carry MIT notices, fmt a permissive copyright notice, raylib a zlib-style notice, toml11 MIT. libdwarf has mixed LGPL-2.1/BSD files per COPYING. Desktop paraLLEl-GS includes LGPL-3.0-or-later material. Presence in the release does not establish final linkage. |
| Game inputs | SLUS_209.84 NTSC-U v1.05. ELF SHA256 5c0411a26247ef9974cd94b844ac5aecbcbf4705db543f51814aeed89da0fd8d. User-owned extracted files, derived C++, VU images, shaders, private caches, objects and VPKs stay local. |

The proposed native hotpaths, original adapters, profiling and build/test code are project engineering. edits.json contains replacement lines and line offsets against local files. No general license grant is assigned to these changes by this snapshot. The existing license and authorship of each base file still matter when applying or sharing adaptations. No binary distribution or license compatibility determination is part of this proposal.

## Notices accompanying this proposal

The notices directory preserves the local upstream license and attribution documents. The software modifications in the 00.04–00.07 checkpoints are X-B02 adaptations made for Vita on 2026-12-08. The retained upstream texts describe their respective components.

| Proposed material | Attribution and scope |
|---|---|
| File #2 override and CDVD edit recipes | The base REO release attributes its original fork contributions under GPL-3.0-only and earlier REO code to sp00nz under MIT. The release notice, fork license and original MIT grant accompany these edits under notices/REO. The upstream notice also identifies separately licensed desktop and server components. |
| EE runtime, kernel, VIF, VU and GS edit recipes | The local PS2Recomp release supplies the GPL version 3 text under notices/PS2Recomp/LICENSE. Retain base-file notices and mark the Vita changes when materializing modified files. |
| Raylib-compatible Vita platform adapter | X-B02 supplies the adapter bodies. Its generator reads the local raylib API declarations. Ramon Santamaria's zlib-style notice accompanies the snapshot under notices/raylib. |
| ARM intrinsic compatibility include | The underlying SSE2NEON header carries the SSE2NEON Contributors' MIT notice under notices/SSE2NEON. The proposed include selects that private-kit header. |
| Optional GXM path | The local VitaGxmDisplay and VitaGxmMemory files attribute the 2026 VitaSX2-NG Project and specify GPL-3.0+. The repository's COPYING.GPLv3 accompanies this attribution under notices/VitaSX2. Only identifiers, hashes and documentation of this dependency appear here. The adapter, its four dependency files and embedded shader programs stay in the private kit. |
| Native hotpaths, telemetry, tests, scripts and handoff | These are X-B02 engineering contributions. This package makes no new grant for original project work. References to the game, SDK, shaders or build products confer no rights to those materials. |

The copied REO notice describes the broader upstream distribution. Software named there, including the optional desktop SMAA path, may be absent from this patch. License text alone does not resolve distribution obligations for a future combined executable.
