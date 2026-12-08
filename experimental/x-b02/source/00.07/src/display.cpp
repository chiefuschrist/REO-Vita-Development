#include "perf.h"
#include "retail_boot_trace.h"
#include <psp2/display.h>
#include <psp2/kernel/sysmem.h>
#include <cstdint>
#include <cstdio>

extern "C" { unsigned int _newlib_heap_size_user = 100u * 1024 * 1024; }
extern bool xbGpuPresent(const uint32_t*,unsigned,unsigned);
bool xbPresent(const uint32_t *src, uint32_t w, uint32_t h) {
    static uint32_t* vram = nullptr;
    static unsigned page = 0;
    static bool failed = false, seen = false;
    if (!src || !w || !h || failed) return false;
    if(xbGpuPresent(src,w,h)){
        if(!seen){for(size_t i=0;i<size_t(w)*h;++i)if(src[i]&0xffffff){seen=true;reoRetailMark("GS first nonblack frame submitted");break;}}
        return true;
    }
    if (!vram) {
        auto id = sceKernelAllocMemBlock("X-B02 display", SCE_KERNEL_MEMBLOCK_TYPE_USER_CDRAM_RW, 4*1024*1024, nullptr);
        if (id < 0 || sceKernelGetMemBlockBase(id, reinterpret_cast<void**>(&vram)) < 0) {
            reoRetailMark("FAIL display allocation"); failed = true; return false;
        }
    }
    auto* dst = vram + page * 960 * 544;
    bool colored = false;
    {
        XbTimer timer(Scale);
        static unsigned indices[960], oldWidth=0;
        if(w!=oldWidth){for(unsigned x=0;x<960;++x)indices[x]=uint64_t(x)*w/960;oldWidth=w;}
        for(unsigned y=0;y<544;++y){
            auto row=src+(uint64_t(y)*h/544)*w;
            auto out=dst+y*960;
            for(unsigned x=0;x<960;++x)out[x]=row[indices[x]];
            if(!seen && !colored)for(unsigned x=0;x<960;++x)if(out[x]&0xffffff){colored=true;break;}
        }
    }
    SceDisplayFrameBuf fb{};
    fb.size=sizeof(fb); fb.base=dst; fb.pitch=960; fb.width=960; fb.height=544;
    fb.pixelformat=SCE_DISPLAY_PIXELFORMAT_A8B8G8R8;
    {XbTimer submit(Submit); if (sceDisplaySetFrameBuf(&fb,SCE_DISPLAY_SETBUF_NEXTFRAME)<0) {
        reoRetailMark("FAIL display submission"); failed=true; return false;
    }
    }
    {XbTimer wait(Wait); if(sceDisplayWaitVblankStart()<0)return false;}
    page ^= 1;
    if (!seen && colored) { seen=true; reoRetailMark("GS first nonblack frame submitted"); }
    return true;
}
