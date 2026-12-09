# Artifact index

SHA-256 identifies bytes. Git commit IDs identify source history. Keep the original archives, binaries, raw logs and retained overlays in their [authorized workspaces](../development-core/WORKSPACES.md). These entries record identities for recovery.

| Artifact | Version or source checkpoint | SHA-256 | Location or use |
| --- | --- | --- | --- |
| Stock guest byte-pressure VPK and log | REOD00015 00.17 | VPK `b85b77467cc2ec5621fb1f66b0baf63f213251f10839359201fb014658edd928`; log `a8be7a72dac12ec00a958daa0e5d948488c18846ba22a164a591556a85d5776d` | [Recovered characterization](GIF-DMA-ADMISSION.md) |
| X-B02 VPK | 00.17 / `38ba5f51f2877c52e6e20b21df685bd40d11e5c1` | `69ddcaae7edcb1e93e7e51942b65455aff7db6c5ebd522dde8467b66c9484d60` | `X-B02/00.17/REO-X-B02-00.17.vpk` |
| X-C01 VPK | 00.01 / `99f9b7e203c1eb00bfe449730a4ece1ea8606a3a` | `5399209e6d431934b2de0d213cbb66481b7530222c9006a793093b789f6e69a2` | `X-C01/REO-X-C01-00.01.vpk`; native geometry lineage |
| X-C01 side VPK | 00.02 / local overlay | `916dc577b0a2d3f49aaeb5731d7afca9946e86aa81958156b36bd90259565f94` | `X-C01-00.02/REO-X-C01-00.02.vpk`; distinct kick transport |
| X-C03 R04 probe VPK | REOFIB001 01.00 / `1132316430b8dd7b41ce93ee9db97695976ea60c` | `fd7cd92fc2bbd1c50a49044c9acab71248e64756a82a96e69d8346d0b994b9ff` | `X-C03-R04-PROBE/diagnostics/x-c03-fiber/build/vita/` |
| X-C03 A1-F VPK | REOA1F001 00.01 / local ignored overlay at 99f9b7e | `5f90cf70cd13753150d2baa92cc13afb473487e081c7913ebb12a31309ce2df1` | `X-C03-R05D-A1-F/local/a1f/build/native/`; pacing/renderer workstreams |
| X-C04-R01 VPK | REOXC4001 00.01 / local rendering-ceiling overlay | `a5f990f0d9be101fffe9c3ad5b5be3e96cc9329d2010edff0e9267e40ecab158` | `X-C04-R01/build/` |
| X-INF02-R01 VPK | REOINF201 00.01 / local overlay, retrospective parent for X-P02 | `26bcf784252773b14e34032143898b421efc7128ee411e3502ef0c95fde1a917` | `X-INF02-R01/build/REO-X-INF02-R01-00.01.vpk` (47,255,551 bytes) |
| INF02 System / four-core physical logs | REOINF201 00.01 | System `4063f86a3565aba3af210357139cbaf2e14f23e7e9ebb6c7fa9bb45c807fcba7`; four-core `c9365662f2342e7cc3f959d2b573cbacb0f9948747e212e4f5a3b46378f54c63` | `assignments/X-P02-R01/evidence/inf02-001.txt` and `inf02-002.txt` |
| X-S01-R03 and C1 host patches | R03 rejected; C1 qualified for host census | R03 `82e755c6a83d1b6c0429e9d54dfedec37cd14065c26ead5197d0185d83619b4b`; C1 `49fa96583a8763b7f8e2c06a62b686741de08a8901d98abb94077700c1997937`; C1 delta `1b24a725a565bfd82606faca3cd666883234709b540bf1415f76219395e70625` | `X-S01-R03/evidence/candidate.patch` and `X-S01-R03-C1/evidence/{corrected,review-delta}.patch` |
| X-P02-R01 private result ZIP | 27 members, 69,261 bytes | `33c0d6ae82ad81a31ac360be14d5d8835f09ab9cf0534a937b2f618626097e6c` | `X-P02-R01/X-P02-R01-private-result.zip` and private preservation copy |
| X-P02-R01 launcher-only patch | Against the retained X-INF02 overlay | `4cb38740b02f1b90be24f302888eb3504e8f6bf7a6a3b1fa6ff63371b488333d` | Private preservation copy; `src/launcher.cpp`, `src/perf.cpp`, `src/cpu_sample.h` |
| X-P02 retail position fixture | 560 original primitive spans | `7cf4a1604a16c17fa3c3c4615fa14cca9a6f41db6a71c988eccfcb84d813293c` | Derived in memory by the retained private extractor |
| RDR-R07 generated factory | Reconfirmed in the X-P02 parent lineage | `a9d81751caa4c2c19706d5bd1992629e20a2099e42f04c5f3680d312a45ad8b0` | Local generated factory and linked ARM archive member/ELF symbol evidence |

The build and archive file identities above were rehashed during consolidation. For earlier artifacts use the [reference-port index](REFERENCE-PORTS.md), [upstream inventory](../upstream/README.md), [historical evidence summaries](../EVIDENCE-SUMMARIES.md), and [X-C03 evidence manifest](https://github.com/chiefuschrist/REO-Vita-Development/blob/f665e1cf6adad3ad9538bde4c4f5016bfe3a2dfd/research/x-c03/EVIDENCE-MANIFEST.tsv). Locate any unavailable artifact through the owner using the fingerprint and existing authorized storage.
