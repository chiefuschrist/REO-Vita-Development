#pragma once
#include "ps2_runtime.h"
#include "ps2_runtime_macros.h"
#include "perf.h"
#include <algorithm>
#include <cstring>
enum Layout {Tagged,Length,Pairs,Words};
extern void xbWalkWork(unsigned count,uint64_t elapsed);

// Consume only a prefix. The generated body executes the final iteration,
// including temporary registers, the branch delay slot and its scheduling poll.
template<Layout kind,int ptr,int ordinal,int bound>
static inline void skipRecords(uint8_t* ram,R5900Context* ctx){
    auto i=GPR_U64(ctx,ordinal),limit=GPR_U64(ctx,bound);
    if(i>=0x7ffffffeu || limit>0x7fffffffu || limit<=i+1)return;
    unsigned left=unsigned(std::min<uint64_t>(63,limit-i-1));
    unsigned n=0,p=GPR_U32(ctx,ptr);
    const unsigned bytes=std::min<uint32_t>(PS2_RAM_SIZE,ps2RamBackingBytes);
    const auto start=sceKernelGetProcessTimeWide();
    for(;n<left;++n){
        constexpr unsigned off=(kind==Tagged||kind==Length)?8:0;
        if((p&3)||uint64_t(p)+off+4>bytes || PS2Runtime::isSpecialAddress(p) ||
           PS2Runtime::isSpecialAddress(p+off))break;
        uint32_t word;
        if constexpr(kind==Tagged){
            memcpy(&word,ram+p,4);
            if(uint64_t(int64_t(int32_t(word)))==GPR_U64(ctx,5))break;
        }
        memcpy(&word,ram+p+off,4);
        p+=kind==Pairs?4+(word<<3):kind==Words?4+(word<<2):word;
    }
    if(n){
        SET_GPR_S32(ctx,ptr,int32_t(p));SET_GPR_S32(ctx,ordinal,int32_t(i+n));
        xbWalkWork(n,sceKernelGetProcessTimeWide()-start);
    }
}
