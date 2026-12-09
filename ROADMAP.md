# Engineering roadmap

1. **Completed** — The approved H2 link change passed a clean Release build and package verification. See the build and artifact records.
2. **Completed** — Recovered and verified both original release archives, all seven nested diagnostic stage manifests, the H2 runtime reference files and H1 headers.
3. **Completed** — The physical stock H2 run passed 32/32. The optional fourth-core comparison requires separate owner approval and can proceed independently of stock runtime work.
4. **Stock C++ primitive checks completed** — The physical run passed 4/4. The 00.10 stock GS worker result confirms nine checks. The 00.11 stock run passed all ten software GS component checks, including the pre-stop drain observation. Stock 00.14 and 00.15 established IRQ progress under serial-based guest pacing. Validate actual byte saturation on stock hardware using the documented 00.17 fixture, then assess DMA completion ordering and cancellation before changing queue admission. Resolve the open runtime questions with original code and representative evidence: target C++ threading and condition variables, size/alignment of R5900Context, whole-runtime memory budget, 64-bit file offsets, GS swizzle discrepancies and synchronization, and retail VU coverage. Synthetic tests and sequential allocation checks establish only their own scope.
5. Use locally verified executable and overlays for extracted-data boot and gameplay validation. Capture representative GS/VU workloads before choosing optimization or core placement.

6. H3 should establish native GPU draw, completion and readback before H4 connects the ordered GS path. H5 requires an integrated runtime initialization record. H6 requires verified File #2 input, game execution and separately documented gameplay. Restore the P0.5 launcher validation path after extracted-data boot.


## Parallel experimental X-C04 native media

[Issue #16](https://github.com/chiefuschrist/REO-Vita-Development/issues/16) and [research checkpoint](research/2026-12-09-x-c04-native-media.md): standalone native video feasibility demonstrated. Next: exact File #2 lifecycle, real runtime memory budget, shared renderer ownership, color/audio oracle, cancellation/cleanup, then isolated opening-only native candidate with natural title transition. Retain original and explicit skip modes. Independent review before integration promotion. No change to main roadmap gates.
