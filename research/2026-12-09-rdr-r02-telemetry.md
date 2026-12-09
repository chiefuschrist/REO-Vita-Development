# Research: RDR-R02 — Runtime instrumentation and rendering-path screening

- Status: verified observations; causal attribution open.
- Date: 2026-12-09; ChatGPT research, owner-operated local tests.
- Issue: #14; shared publication base: b0e3db1a5210b3939ef9d9cd9fa4963a68f906cd (not the private runtime revision).
- Scope: desktop validation for Vita; no separate PC port.
- Publication: sanitized summary; raw retail material, compiled artifacts and private evidence remain local.

## Question and source inventory
Can existing telemetry guide Vita work? Reviewed matching v1.0.21-rc1 kit/dependency source: docs/LIVE_SLOWDOWN_CHECKER.md, ps2_runtime.cpp, ps2_memory.cpp, ps2_gs_gpu.cpp, async_vif1.h, bootstrap and launcher route. Local RDR-05A/C/E, 06A/D, 07A–D records; preserve notices, no source redistribution here. Accessed 2026-12-09.
## Findings
- RDR-05A: 3119 presentation ticks, 3118 intervals spanning 51.9668 s; mean 16.6667 ms, p95 17.1772, p99 17.8445, max 19.5008; no interval >20 ms. Native recorder handshake absent; separate frame CSV populated. Presentation is not unique game updates or GPU completion.
- RDR-05E: inspected original-vs-kit hunks differ in lifecycle/worker guards, sound reset and GS lifecycle; no steady-state admission/pacing change shown in scoped hunks. Preserve guards. Missing source recorder initialization is a plausible explanation, not binary proof.
- RDR-06A async vs sync: one manual screen, little perceived difference, unmatched workloads. RDR-06D automated route stopped at scenario selection and timed out at 180 s; heartbeat continued. Navigation-driver failure, not proven freeze.
- RDR-07A parallel vs software screen: software visibly slower with delayed controls. Mean counted VIF1 transfer elapsed ~1.376 vs 15.899 ms; different workloads, presentation paths, duration. Timer includes callback, GIF drain and mutex acquisition; not isolated VU or rasterizer compute.
- Existing VIF/VU/XGKICK scopes overlap and are not additive. Registered whole-program count does not measure coverage. Prior File #1 upstream VU work establishes a reusable methodology, not File #2 cause or speedup.
## Alternatives and recommendation
Reuse existing profiler and replay utilities rather than custom profiling; defer recorder/menu repair and desktop-only tuning until needed for a Vita decision. Use matched guest-progress measures and source-defined counters. Scheduling remains separate (#9/#12).
## Validation and continuity
For future changes require matched workload, independent correctness evidence and target device results. No repeat screen needed now. Local RDR-05A archive digest 5f7d3ecc0b29541b5c108d8d0f48d5a8d3a5756b96811932492a8b9973c4416a; raw archive not uploaded. RDR-R03/R06 address reusable correctness.
