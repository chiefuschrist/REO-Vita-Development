# Research: RDR-R03 — Source correspondence and reusable correctness tools

- Status: source correspondence verified within scope; R06 subsequently qualifies desktop full-table replay.
- Date: 2026-12-09; ChatGPT research, owner-operated local tests.
- Issue: #14; shared publication base: b0e3db1a5210b3939ef9d9cd9fa4963a68f906cd (not the private runtime revision).
- Scope: desktop validation for Vita; no separate PC port.
- Publication: sanitized summary; raw retail material, compiled artifacts and private evidence remain local.

## Question and source inventory
Which desktop runtime components correspond to Vita workspaces? Owner RDR-08A inventory (normalized LF SHA-256, underlying files not independently recomputed by reviewer); RDR-08B/C upstream tools/vu_whole_aot/README.md, check.cpp, run-check.bat, tools/gs_dump_replay/CMakeLists.txt and local File #2 factory. Matching RC1 archives (R01); accessed 2026-12-09. Private main HEAD reported 61364262a05aa0bef3cabe93dc2dbb4b2bf030c2, not full runtime source commit or VPK proof.
## Findings
Five of seven inspected local upstream/candidate source files match desktop kit after LF normalization: async_vif1.h, ps2_memory.cpp, ps2_vu1.cpp, ps2_gs_rasterizer.cpp, vu_cost_attribution.cpp. ps2_runtime.cpp and ps2_gs_gpu.cpp differ. Normalized VU interpreter digest fff24d835b764bfa8fd2271fb7a775186b1ed0dea00f626cd569b52649ee983d. X-B02 00.07 and X-C01 00.02 contain differing VU sources; exact VPK correspondence unproved.
The existing seven-unit C++20 oracle compares table-disabled vs table-enabled execution: complete VU state, 16 KiB data and ordered GIF packet lists; selection count and five timing samples. Shared interpreter means independent reference required for interpreter changes. Selection does not prove no fallback. Original Windows runner MSVC/clang-cl; R06 qualified LLVM-MinGW adaptation. Mac/ARM execution not yet qualified. GS replay located but not run.
## Alternatives and recommendation
Reuse existing comparison code and preserve separately compiled pristine reference; do not infer hardware accuracy from interpreter parity. Reuse GS replay only after its capture schema/dependencies qualify. Keep generated fixtures private, use portable synthetic tests for approved cloud work.
## Validation and continuity
Require fixture identities, exact outputs, negative controls and target FP/SIMD checks; no source variant promoted. R06 reports actual full-table pass and default selection failure. Local source inventory record digest b3fae99d178d6f44c8db09d1434b5404a0bafb690a95badb5eb4e05239b82624; record remains local.
