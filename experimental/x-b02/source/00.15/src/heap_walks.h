#pragma once
// These prefixes contain only ordinary RAM reads. The generated function still
// performs the terminal test, mutation and next cooperative scheduling poll.
enum class HeapSearch {Vacant,Gap,Ascending,Descending};
extern void xbHeapWork(unsigned kind,unsigned count,uint64_t elapsed);
template<HeapSearch kind>
static inline void skipHeap(uint8_t* ram,R5900Context* ctx){
    const unsigned bytes=std::min<uint32_t>(PS2_RAM_SIZE,ps2RamBackingBytes);
    auto span=[&](uint64_t p,unsigned n){return !(p&3) && p+n<=bytes &&
        !PS2Runtime::isSpecialAddress(uint32_t(p)) && !PS2Runtime::isSpecialAddress(uint32_t(p+n-1));};
    auto word=[&](uint32_t p){uint32_t v;memcpy(&v,ram+p,4);return v;};
    auto link=[&](uint32_t p){uint16_t v;memcpy(&v,ram+p+14,2);return v;};
    auto sx=[](uint32_t x){return uint64_t(int64_t(int32_t(x)));};
    const auto start=sceKernelGetProcessTimeWide();
    unsigned n=0;
    if constexpr(kind==HeapSearch::Vacant){
        auto owner=GPR_U32(ctx,4);
        if(!span(owner,12))return;
        const uint64_t table=word(owner+8),end=GPR_U64(ctx,5);
        auto i=GPR_U64(ctx,16);
        if(end>0x7fffffffu || i>=end)return;
        while(n<63 && i+1<end){
            uint64_t slot=table+i*16;
            if(!span(slot,16) || !word(uint32_t(slot)+4))break;
            ++i;++n;
        }
        if(n)SET_GPR_S32(ctx,16,int32_t(i));
    }else if constexpr(kind==HeapSearch::Gap){
        auto cur=GPR_U32(ctx,3),idx=GPR_U32(ctx,4);
        auto owner=GPR_U32(ctx,19);
        if(!span(owner,28) || idx>65535 || GPR_U64(ctx,7)!=65535)return;
        uint32_t align=word(owner+24);
        for(;n<63;++n){
            uint64_t next=uint64_t(GPR_U32(ctx,2))+idx*16;
            if(!span(cur,16)||!span(next,16))break;
            uint32_t begin=(word(cur)+word(cur+4)+align-1)&~(align-1);
            if(sx(word(uint32_t(next))-begin)>=GPR_U64(ctx,16))break;
            unsigned after=link(uint32_t(next));
            if(after==65535)break;
            cur=uint32_t(next);idx=after;
        }
        if(n){SET_GPR_S32(ctx,3,int32_t(cur));SET_GPR_U32(ctx,4,idx);}
    }else{
        uint32_t cur=GPR_U32(ctx,11),key=0,index=0;
        for(;n<63;++n){
            if(!span(cur,16))break;
            unsigned next=link(cur);
            if(next==GPR_U64(ctx,7))break;
            uint64_t slot=uint64_t(GPR_U32(ctx,8))+next*16;
            if(!span(slot,16))break;
            uint32_t candidate=word(uint32_t(slot));
            bool advance=kind==HeapSearch::Ascending?sx(candidate)<GPR_U64(ctx,9):sx(candidate)>GPR_U64(ctx,9);
            if(!advance)break;
            index=next;cur=uint32_t(slot);key=candidate;
        }
        if(n){
            SET_GPR_U32(ctx,3,index);SET_GPR_S32(ctx,11,int32_t(cur));
            if constexpr(kind==HeapSearch::Ascending){SET_GPR_U64(ctx,6,1);}
            else {SET_GPR_S32(ctx,6,int32_t(key));SET_GPR_U64(ctx,1,1);}
        }
    }
    if(n)xbHeapWork(unsigned(kind),n,sceKernelGetProcessTimeWide()-start);
}
