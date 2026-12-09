# Research: RDR-R06 — File #2 workload capture and standalone VU replay

- Status: full-table corpus gate passed; default-table selection gate failed.
- Date: 2026-12-09; ChatGPT research, owner-operated local tests.
- Issue: #14; shared publication base: b0e3db1a5210b3939ef9d9cd9fa4963a68f906cd (not the private runtime revision).
- Scope: desktop validation for Vita; no separate PC port.
- Publication: sanitized summary; raw retail material, compiled artifacts and private evidence remain local.

## Question and source inventory
Can real File #2 inputs be captured and replayed with installed LLVM-MinGW? RC1 reconstructed runtime, ps2_vu1.cpp VuCapture, tools/vu_whole_aot/check.cpp and run-check.bat, tools/vu_nop_check/main.cpp, isolated stubs, generated local whole-program factory. Original MSVC/clang-cl runner adapted for LLVM-MinGW precise math without changing comparison logic. Exact upstream Git identity unresolved; local source manifest retained. Accessed 2026-12-09.
## Findings
RDR-10B-vu-capture.ps1: rebuilt RDR-10A, parallel GS, async VIF1, 65 s capture-clock delay, limit 64. First observed 113.142 s after launch; exit 0 after 180.668 s, 55555/55555 submitted/completed, 0 failures. 64/64 structurally valid, all traces nonempty, two code images (61 and 3 inputs). No explicit owner gameplay observation for this run; no performance inference from capture, no verified phase trigger.
RDR-10C-oracle.py in WSL: seven units compiled in 10.3185672 s, replay exit 0, process 0.1719547 s. Full table 64/64 comparisons and 64/64 selection, 632-byte state, 16384-byte data, 56 GIF packets/58304 bytes; checksum 494560. Five corpus timings (ms) baseline 0.7738, 0.7795, 0.7803, 0.7799, 0.7744; candidate 0.2360, 0.2329, 0.2289, 0.2282, 0.2331; means 0.77758 and 0.23182, ~3.35x isolated desktop ratio. Sub-ms, concentrated corpus, shared interpreter; selection does not prove absence of fallback. No game or Vita performance claim.
RDR-10D-default-replay.py: same existing oracle invoked with --default, exit 1 after 0.0668499 s, explicit failure "One or more captures did not select the supplied table". No state/data/packet mismatch reported in supplied tail. At least one capture unselected; exact count, images and entries not established. No success result JSON reported. Do not infer correctness of all default outputs from failure alone.
## Alternatives and recommendation
Reuse upstream checker rather than rewrite. Preserve full-table pass and default failure as distinct results. Do not enable all experimental programs to force default coverage. Map eligibility per image/entry using original selector and local catalogue. Coverage characterization, not a correctness fix. Preserve pristine independent interpreter reference before testing interpreter changes.
## Validation and continuity
Next task: bounded read-only eligibility map or per-capture replay; record selected/unselected counts and reasons, preserve all original tests. Choose pinned Vita candidate in separate task after coordination with #9/#12/#13; independent reference where needed, appropriate ARM/hardware and integrated tests. Keep raw captures/factory/executables locally. Qwen not qualified, no extra paid calls or hardware changes. Explicit gameplay observation/audio for rebuilt run remains open.
