#include "ps2_runtime.h"
#include "ps2_runtime_macros.h"
#include "retail_boot_trace.h"
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstring>

namespace reo_parent_natural { extern std::atomic<std::size_t> actualOwnerBindingCount; }
extern void sub_001DC4B0_0x1dc4b0(uint8_t*, R5900Context*, PS2Runtime*);
extern void sub_001DCAB0_0x1dcab0(uint8_t*, R5900Context*, PS2Runtime*);

namespace {
struct Totals {
    std::atomic<unsigned> calls{}, fallbacks{};
    std::atomic<unsigned long long> units{}, micros{};
};
Totals copies, conversions;
bool originals;
using Clock = std::chrono::steady_clock;
struct Measurement {
    Totals& totals;
    Clock::time_point start = Clock::now();
    uint32_t units = 0;
    explicit Measurement(Totals& t) : totals(t) { ++totals.calls; }
    ~Measurement() {
        totals.units.fetch_add(units, std::memory_order_relaxed);
        totals.micros.fetch_add(std::chrono::duration_cast<std::chrono::microseconds>(
            Clock::now()-start).count(), std::memory_order_relaxed);
    }
};

// Only direct low EE RAM is eligible. The generated paths handle aliases,
// wrapping, special mappings and watched writes with their original hooks.
bool directRam(uint32_t address, uint64_t bytes) {
    return uint64_t(address) + bytes <= std::min<uint32_t>(PS2_RAM_SIZE, ps2RamBackingBytes);
}
bool originalRequired(R5900Context* ctx, uint32_t entry, uint32_t end) {
    const auto ra = GPR_U32(ctx,31);
    return originals || ctx->pc != entry || (ra >= entry && ra < end) ||
        reo_parent_natural::actualOwnerBindingCount.load(std::memory_order_acquire);
}

void copyForward(uint8_t* ram, R5900Context* ctx, PS2Runtime* runtime) {
    Measurement call(copies);
    const auto count = GPR_S64(ctx,6);
    const auto dst = GPR_U32(ctx,4), src = GPR_U32(ctx,5);
    if (originalRequired(ctx,0x1dc4b0,0x1dc4e0) || count <= 0 || count > INT32_MAX ||
        !directRam(src,count) || !directRam(dst,count) || ps2PathWatchIntersects(dst,count)) {
        ++copies.fallbacks;
        sub_001DC4B0_0x1dc4b0(ram,ctx,runtime);
        call.units = GPR_U32(ctx,4) - dst;
        return;
    }
    const bool overlap = dst < src + count && src < dst + count;
    SET_GPR_U64(ctx,7,0);
    ctx->in_delay_slot = false;
    ctx->branch_pc = 0x1dc4d0;
    while (call.units < count) {
        SET_GPR_U64(ctx,3,GPR_U64(ctx,5));
        ctx->pc = 0x1dc4b8;
        if (runtime->shouldPreemptGuestExecution()) return;
        const auto n = std::min<uint32_t>(1024, uint32_t(count) - call.units);
        auto* to = ram + dst + call.units;
        auto* from = ram + src + call.units;
        if (!overlap) std::memcpy(to,from,n);
        else for (uint32_t i=0; i<n; ++i) to[i] = from[i];
        call.units += n;
        SET_GPR_S32(ctx,4,dst+call.units);
        SET_GPR_S32(ctx,5,src+call.units);
        SET_GPR_S32(ctx,7,call.units);
    }
    SET_GPR_U64(ctx,3,GPR_U64(ctx,5));
    ctx->pc = GPR_U32(ctx,31);
}

void convertAlpha(uint8_t* ram, R5900Context* ctx, PS2Runtime* runtime) {
    Measurement call(conversions);
    const auto width = GPR_S64(ctx,5), height = GPR_S64(ctx,6);
    const auto base = GPR_U32(ctx,4);
    const bool bounded = width > 0 && height > 0 && width <= PS2_RAM_SIZE/4 &&
        height <= (PS2_RAM_SIZE/4)/width;
    const uint32_t bytes = bounded ? uint32_t(width*height*4) : 0;
    if (originalRequired(ctx,0x1dcab0,0x1dcb24) || !bounded ||
        !directRam(base,bytes) || ps2PathWatchIntersects(base,bytes)) {
        ++conversions.fallbacks;
        sub_001DCAB0_0x1dcab0(ram,ctx,runtime);
        call.units = (GPR_U32(ctx,4) - base)/4;
        return;
    }
    SET_GPR_U64(ctx,8,0);
    SET_GPR_S32(ctx,7,255);
    SET_GPR_U64(ctx,3,1);
    ctx->in_delay_slot = false;
    ctx->branch_pc = 0x1dcab4;
    for (uint32_t row=0; row<height; ++row) {
        ctx->pc = 0x1dcabc;
        if (runtime->shouldPreemptGuestExecution()) return;
        ctx->branch_pc = 0x1dcabc;
        SET_GPR_U64(ctx,9,0);
        for (uint32_t col=0; col<width;) {
            ctx->pc = 0x1dcac4;
            if (runtime->shouldPreemptGuestExecution()) return;
            const auto n = std::min<uint32_t>(256,uint32_t(width)-col);
            auto* pixel = ram + base + 4*call.units;
            bool sawOpaque = false;
            for (uint32_t i=0; i<n; ++i) {
                auto& alpha = pixel[4*i+3];
                sawOpaque |= alpha == 255;
                alpha = alpha == 255 ? 128 : (alpha == 1 ? 1 : alpha >> 1);
            }
            if (sawOpaque) ctx->branch_pc = 0x1dcad0;
            col += n;
            call.units += n;
            SET_GPR_S32(ctx,4,base+4*call.units);
            SET_GPR_S32(ctx,9,col);
        }
        SET_GPR_S32(ctx,8,row+1);
    }
    SET_GPR_U64(ctx,3,0);
    ctx->pc = GPR_U32(ctx,31);
}
}

void xbBindTextureHotpaths(PS2Runtime& runtime) {
    FILE* flag = std::fopen("ux0:data/REOXRT001/original-hotpaths.flag","rb");
    originals = flag != nullptr;
    if (flag) std::fclose(flag);
    runtime.registerFunction(0x1dc4b0,copyForward);
    runtime.registerFunction(0x1dcab0,convertAlpha);
    reoRetailMark(originals ? "texture hotpaths: originals" : "texture hotpaths: native");
}
void xbReportTextureHotpaths() {
    char line[256];
    std::snprintf(line,sizeof(line),
        "texture copy calls=%u bytes=%llu us=%llu fallback=%u alpha calls=%u pixels=%llu us=%llu fallback=%u",
        copies.calls.load(),copies.units.load(),copies.micros.load(),copies.fallbacks.load(),
        conversions.calls.load(),conversions.units.load(),conversions.micros.load(),conversions.fallbacks.load());
    reoRetailMark(line);
}
