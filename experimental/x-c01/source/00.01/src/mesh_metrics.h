#pragma once
#include <atomic>
#include <cstdint>
namespace xc {
inline std::atomic<uint32_t> published[3]{},matched{},missed{},indexReuse{},indexTotal{},drawCalls{},cacheQueued{},packetQueued{},cacheFallback{},packetFallback{},poseHit{},poseMiss{},uploadHit{},uploadMiss{},assetHit{},assetMiss{},projectionHit{},projectionMiss{},streams{},vertices{},submitted{},genericTags{},layoutFallback{},shapeFallback{},bulkTris{},bufferHit{},bufferMiss{},bufferInsert{};
inline std::atomic<uint64_t> savedPairs{},writtenBytes{},loopUs[3]{};
inline std::atomic<uint32_t> loops[3]{},declined[3]{};
}
inline thread_local uint8_t xcDrawSource=0;
bool xbFlag(const char*);
inline bool xcNative(){static const bool enabled=xbFlag("native-mesh");return enabled;}
