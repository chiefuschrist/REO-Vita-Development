# H1 allocator compatibility

DLTcollab/sse2neon tag v1.8.0 resolves to commit 3cf69760cc6fdc45a5d70f0d42a8f079489f9867. The shallow checkout retains its [license](../../LICENSES/SSE2NEON-MIT.txt). The [standalone patch](v1.8.0-vita-allocator.patch) is relative to that dependency root. It adds malloc.h before the include guard and changes the aligned-allocation fallback from posix_memalign to memalign, checking the returned pointer. This records the Vita/newlib compatibility change used for H1. Its unconditional scope should be reviewed before reuse on other platforms.

| sse2neon.h version | SHA-256 |
|---|---|
| Tagged Git blob and preserved .original | 07723c9f9457dd4316f1fde3dd4eb6f31dd67d9955f6c21f4e609ac1698be48a |
| Imported working header | dffbd30d35251b5c0716634a2734034db7268125bf35eddcb90f84b6b0387cc4 |

The patch was replayed on a temporary copy of the original and the result compared byte-for-byte with the working H1 header. The [stage notes](../../imports/REO-Vita-P0.7B/START_HERE.md) attribute the H1 build to this edit. The archived physical log records 38/38. It contains no installed VPK digest or dedicated allocator test. The historical P0.5 suggestion of v1.9.1 is distinct from the pinned H1 version.
