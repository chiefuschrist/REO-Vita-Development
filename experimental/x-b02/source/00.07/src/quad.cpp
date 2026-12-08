#include "perf.h"
#include "ps2_runtime.h"
#include "ps2_runtime_macros.h"
#include "retail_boot_trace.h"
#include <algorithm>
#include <cstring>
namespace reo_parent_natural { extern std::atomic<std::size_t> actualOwnerBindingCount; }
extern void sub_0015EDC8_0x15edc8(uint8_t*,R5900Context*,PS2Runtime*);
namespace {
uint8_t* mapped(uint8_t* ram,PS2Runtime* rt,uint32_t addr,uint64_t bytes){
    if(addr&15)return nullptr;
    if(uint64_t(addr)+bytes<=std::min<uint32_t>(PS2_RAM_SIZE,ps2RamBackingBytes))return ram+addr;
    // Exclude the mirrored resident ROW/COL window near the scratchpad end.
    if(addr>=0x70000000 && uint64_t(addr)+bytes<=0x70003d00)
        return rt->memory().getScratchpad()+(addr-0x70000000);
    return nullptr;
}
void quad(uint8_t* ram,R5900Context* ctx,PS2Runtime* rt){
    uint32_t src=GPR_U32(ctx,4),dst=GPR_U32(ctx,5),left=GPR_U32(ctx,6);
    uint64_t bytes=uint64_t(left)*16;
    auto from=mapped(ram,rt,src,bytes),to=mapped(ram,rt,dst,bytes);
    if(!left || !from || !to || ctx->pc!=0x15edc8 || GPR_U32(ctx,31)==0x15edc8 ||
       ps2PathWatchIntersects(dst&PS2_RAM_MASK,bytes) || reo_parent_natural::actualOwnerBindingCount.load()){
        XbTimer timing(QuadFallback);sub_0015EDC8_0x15edc8(ram,ctx,rt);return;
    }
    XbTimer timing(Quad);
    const bool overlap=src<uint64_t(dst)+bytes && dst<uint64_t(src)+bytes;
    while(left){
        unsigned n=std::min(left,64u),size=16*n;
        if(overlap){
            for(unsigned i=0;i<size;i+=16){__m128i q;memcpy(&q,from+i,16);memcpy(to+i,&q,16);}
        }else memcpy(to,from,size);
        memcpy(&ctx->r[2],to+size-16,16);
        from+=size;to+=size;src+=size;dst+=size;left-=n;
        SET_GPR_S32(ctx,4,src);SET_GPR_S32(ctx,5,dst);SET_GPR_S32(ctx,6,left);
        ctx->branch_pc=0x15edd8;ctx->in_delay_slot=false;
        if(left && rt->shouldPreemptGuestExecution())return;
    }
    ctx->pc=GPR_U32(ctx,31);
}
}
void xbBindQuad(PS2Runtime& rt){
    if(!xbFlag("original-quad")){rt.registerFunction(0x15edc8,quad);reoRetailMark("native quadword copy registered");}
}
