#pragma once
namespace reo_parent_natural {extern std::atomic<std::size_t> actualOwnerBindingCount;}
extern void xbBulkWork(unsigned which,unsigned units);
inline void skipResourceWords(uint8_t* ram,R5900Context* ctx){
    const unsigned src=GPR_U32(ctx,4),dst=GPR_U32(ctx,2),header=GPR_U32(ctx,17),i=GPR_U32(ctx,5);
    const unsigned limit=std::min<uint32_t>(PS2_RAM_SIZE,ps2RamBackingBytes);
    if((src|dst|header)&3 || uint64_t(header)+28>limit || GPR_U64(ctx,5)!=i ||
       reo_parent_natural::actualOwnerBindingCount.load(std::memory_order_relaxed))return;
    uint32_t length;memcpy(&length,ram+header+24,4);unsigned words=length>>2;
    if(i>=words || words-i<2)return;
    unsigned n=std::min(256u,words-i-1),bytes=4*n;
    if(uint64_t(src)+bytes>limit || uint64_t(dst)+bytes>limit || ps2PathWatchIntersects(dst,bytes) ||
       (dst<uint64_t(src)+bytes && src<uint64_t(dst)+bytes) ||
       (dst<uint64_t(header)+28 && header+24<uint64_t(dst)+bytes))return;
    memcpy(ram+dst,ram+src,bytes);
    SET_GPR_S32(ctx,4,src+bytes);SET_GPR_S32(ctx,2,dst+bytes);SET_GPR_S32(ctx,5,i+n);
    xbBulkWork(0,bytes);
}
inline void skipResourceFill(uint8_t* ram,R5900Context* ctx){
    const auto limit=GPR_S64(ctx,6),i=GPR_S64(ctx,7);
    if(i<0 || i>=INT32_MAX || limit>INT32_MAX || limit<=i+1 || reo_parent_natural::actualOwnerBindingCount.load(std::memory_order_relaxed))return;
    const unsigned n=std::min<int64_t>(1024,limit-i-1),dst=GPR_U32(ctx,4);
    if(uint64_t(dst)+n>std::min<uint32_t>(PS2_RAM_SIZE,ps2RamBackingBytes) || ps2PathWatchIntersects(dst,n))return;
    memset(ram+dst,uint8_t(GPR_U32(ctx,5)),n);
    SET_GPR_S32(ctx,4,dst+n);SET_GPR_S32(ctx,7,int32_t(i+n));xbBulkWork(1,n);
}
inline void skipResourceChunks(uint8_t* ram,R5900Context* ctx){
    // The retail delay slot normally makes v0 and a0 identical at entry.
    if(GPR_U64(ctx,2)!=GPR_U64(ctx,4))return;
    auto i=GPR_U32(ctx,6);skipRecords<Length,4,6,5>(ram,ctx);
    if(GPR_U32(ctx,6)!=i){SET_GPR_U64(ctx,2,GPR_U64(ctx,4));xbBulkWork(2,GPR_U32(ctx,6)-i);}
}

inline void skipPackedRecords(uint8_t* ram,R5900Context* ctx){
    const uint32_t src=GPR_U32(ctx,16),dst=GPR_U32(ctx,5),header=GPR_U32(ctx,17);
    const unsigned limit=std::min<uint32_t>(PS2_RAM_SIZE,ps2RamBackingBytes);
    if(((src|dst|header)&1) || uint64_t(header)+4>limit ||
       reo_parent_natural::actualOwnerBindingCount.load(std::memory_order_relaxed))return;
    uint16_t count;memcpy(&count,ram+header+2,2);
    const auto ordinal=GPR_U64(ctx,4);
    if(ordinal>=count || count-ordinal<2)return;
    unsigned n=std::min(128u,count-unsigned(ordinal)-1),bytes=n*8;
    if(uint64_t(src)+bytes>limit || uint64_t(dst)+bytes>limit || ps2PathWatchIntersects(dst,bytes) ||
       (dst<uint64_t(src)+bytes && src<uint64_t(dst)+bytes) ||
       (dst<uint64_t(header)+4 && header+2<uint64_t(dst)+bytes))return;
    memcpy(ram+dst,ram+src,bytes);
    SET_GPR_S32(ctx,16,src+bytes);SET_GPR_S32(ctx,5,dst+bytes);SET_GPR_S32(ctx,4,unsigned(ordinal)+n);
    xbBulkWork(3,bytes);
}
