# Original source recovery

The owner-supplied migration recovered both release ZIPs after the earlier local search. The originals remain under `migration/upstream/`. On 2026-12-05 both matched the handoff and migration manifest. Each extracted file under the Git-ignored `upstream/reference/<archive stem>/` matched its ZIP member. Treat these local trees as read-only references.

| Filename | Verified SHA-256 |
|---|---|
| reo-1.0.21-rc1.zip | e9324668a08712576c11ee39f15a96ed928cbda46caf4babb68d3e18feccba72 |
| RE-Outbreak-v1.0.21-rc1-Dependency-Sources.zip | a829de21db66a4cd238f05b08bcaa8027d8f13851db1bc2b6c8b73fa46133780 |

The dependency bundle contains the patched PS2Recomp tree, additional dependency sources and RC2-PATCHES.json. That embedded record identifies base `c46d1c7d8ab00fbfa18d2c1f764c559e4e5dc78f` and rootRevision `54e1a9f4b6a8a234d3af21f10eb56be41b7fea1e`. These are declarations from the supplier. The three H2 reference files (GS GPU, GS rasterizer and runtime) and the imported H1 runtime headers match the recovered tree byte-for-byte. The REO tree retains LICENSE, LICENSES and NOTICE.md, and the dependency tree retains component licenses. Keep full sources local. The REO README identifies File #2 NTSC-U v1.05 (SLUS-20984) as the expected input. Local disc and overlay identification remain pending.

Migration and source comparison record (preserved locally)

The original resolver function from nested P0.6A original-resolver.cmake occurs in the recovered PS2Recomp/ps2xRuntime/CMakeLists.txt. The historical cache-key change remains a candidate for integrated runtime linkage.
