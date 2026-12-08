// Aggregate once per band or packet. No atomics on the inner pixel path.
std::atomic<uint64_t> triangleBands{},triangleSamples{},triangleReuse{},trianglePixels{},triangleKilled{};
std::atomic<uint64_t> gpuBatches{},gpuTriangles{},gpuCommitUs{},gpuFallback{},gpuFailure{};
std::atomic<uint64_t> spriteHit{},spriteMiss{},spriteCacheDraws{};
std::atomic<uint64_t> pipelineCounts[16]{};
std::atomic<uint64_t> texHits{},texMiss{},texInvalid{},texDecodeUs{};
std::atomic<uint64_t> spriteParallel{};
std::atomic<uint64_t> batchWallUs{};
std::atomic<uint64_t> highFormatDraws[3]{};
std::atomic<uint64_t> hwReject[6]{};
std::atomic<uint64_t> oldBatchLimits[8]{};
std::atomic<uint64_t> fogInputs[3]{}; // FGE triangles with full, constant lower, or varying fog factors
std::atomic<uint64_t> noRaster[3]{};
