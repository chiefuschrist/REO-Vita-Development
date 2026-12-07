# H3 transcript recovery checkpoint

Issue #5 research used main at `b0e3db1a5210b3939ef9d9cd9fa4963a68f906cd`. Read the [original specification](../h3-native-gpu.md), the [PQ1 challenge](../h3-pq1.md), then the [proposed PQ2 amendment](../h3-pq2.md). PQ2 records the current recommendation. Native toolchain identity, shader provenance and physical validation remained open at handoff.

The [recovery manifest](RECOVERY-MANIFEST.tsv) uses paths inside the recovered package and records the original recovery-stage dispositions. Seven of twelve payloads matched SHA-256 values printed in the transcript. Five were reconstructed without a separately visible original digest.

| Checkpoint content | Provenance |
| --- | --- |
| Research index, original specification and PQ2 | Byte-exact original files. |
| [Synthetic oracle](oracle_challenge.py) | Byte-exact recovered Python source. |
| PQ1 | Path-neutral edition of the byte-exact local recovery. Historical paths and example commands were edited for this checkpoint. The manifest's PQ1 hash identifies the original. |
| Manifest and this guide | Recovery metadata. This guide was written for the checkpoint. |

The PQ1 host run historically accepted all 16 reference frames, rejected 240 wrong-generation pairs and 10 injected faults, and accepted a padding mutation. The transcribed stdout has no independently visible original hash. These observations are host evidence only. The earlier 4/4 runs were the separate C++ Threads diagnostic.

The two transport patches matched their original hashes. Their changes are represented by the committed documents. The separately reconstructed owner commands, probe source and probe build instructions are extracts of the verified PQ2 text. START_HERE, raw stdout, the ZIP and local review aids remain with the recovery export. The original GXP bytes and owner-local SDK/runtime materials are outside this checkpoint.
