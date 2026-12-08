#include "retail_boot_trace.h"
#include <psp2/display.h>
#include <psp2/kernel/sysmem.h>
#include <cstdint>
#include <cstdio>

extern "C" { unsigned int _newlib_heap_size_user = 100u * 1024 * 1024; }
void xbPresent(const uint32_t *src, uint32_t w, uint32_t h) {
    static uint32_t* vram = nullptr;
    static unsigned page = 0;
    static bool failed = false, seen = false;
    if (!src || !w || !h || failed) return;
    if (!vram) {
        auto id = sceKernelAllocMemBlock("X-B02 display", SCE_KERNEL_MEMBLOCK_TYPE_USER_CDRAM_RW, 4*1024*1024, nullptr);
        if (id < 0 || sceKernelGetMemBlockBase(id, reinterpret_cast<void**>(&vram)) < 0) {
            reoRetailMark("FAIL display allocation"); failed = true; return;
        }
    }
    auto* dst = vram + page * 960 * 544;
    bool colored = false;
    for (unsigned y = 0; y < 544; ++y)
        for (unsigned x = 0; x < 960; ++x) {
            auto p = src[(y*h/544)*w + x*w/960];
            dst[y*960+x] = p;
            colored |= (p & 0x00ffffffu) != 0;
        }
    SceDisplayFrameBuf fb{};
    fb.size=sizeof(fb); fb.base=dst; fb.pitch=960; fb.width=960; fb.height=544;
    fb.pixelformat=SCE_DISPLAY_PIXELFORMAT_A8B8G8R8;
    if (sceDisplaySetFrameBuf(&fb,SCE_DISPLAY_SETBUF_NEXTFRAME)<0) {
        reoRetailMark("FAIL display submission"); failed=true; return;
    }
    sceDisplayWaitVblankStart();
    page ^= 1;
    if (!seen && colored) { seen=true; reoRetailMark("GS first nonblack frame submitted"); }
}
