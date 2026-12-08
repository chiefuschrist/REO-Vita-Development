#pragma once
#include <atomic>
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>
inline thread_local int g_currentThreadId=1;
using Quad=unsigned __int128;
struct R5900Context { uint32_t pc{},branch_pc{}; bool in_delay_slot{}; Quad r[32]{};uint64_t lo{},hi{};float f[32]{}; };
struct PS2Runtime;
void service(uint8_t*,R5900Context*,PS2Runtime*);
struct PS2Runtime {
    using RecompiledFunction=void(*)(uint8_t*,R5900Context*,PS2Runtime*);
    std::map<unsigned,RecompiledFunction> f;
    bool shouldPreemptGuestExecution() const {return false;}
    bool hasFunction(unsigned pc){return f.count(pc);}
    RecompiledFunction lookupFunction(unsigned pc){return f.count(pc)?f.at(pc):service;}
    void registerFunction(unsigned pc,RecompiledFunction fn){f[pc]=fn;}
    void registerOverlayFunction(unsigned base,unsigned magic,unsigned offset,unsigned id,unsigned pc,RecompiledFunction fn){
        assert(base==(pc<0x580000?0x38c400:0x58d000) && id==(pc==0x6190c0?3:pc<0x580000?1:2) && magic==0x336f574d && offset==4);
        f[pc]=fn;
    }
};
template<class T> T load(const uint8_t* b,unsigned a){T v;assert(a<=0x2000000-sizeof v);memcpy(&v,b+a,sizeof(v));return v;}
template<class T> void store(uint8_t* b,unsigned a,T v){assert(a<=0x2000000-sizeof v);memcpy(b+a,&v,sizeof(v));}
#define READ8(a) load<uint8_t>(rdram,a)
#define READ16(a) load<uint16_t>(rdram,a)
#define READ32(a) load<uint32_t>(rdram,a)
#define READ64(a) load<uint64_t>(rdram,a)
#define READ128(a) load<Quad>(rdram,a)
#define WRITE8(a,v) store<uint8_t>(rdram,a,v)
#define WRITE16(a,v) store<uint16_t>(rdram,a,v)
#define WRITE32(a,v) store<uint32_t>(rdram,a,v)
#define WRITE64(a,v) store<uint64_t>(rdram,a,v)
#define WRITE128(a,v) store<Quad>(rdram,a,v)
#define GPR_U32(c,n) uint32_t((c)->r[n])
#define GPR_U64(c,n) uint64_t((c)->r[n])
#define GPR_S64(c,n) int64_t((c)->r[n])
#define GPR_VEC(c,n) ((c)->r[n])
#define SET_GPR_U32(c,n,v) ((c)->r[n]=uint32_t(v))
#define SET_GPR_S32(c,n,v) ((c)->r[n]=uint64_t(int64_t(int32_t(v))))
#define SET_GPR_S64(c,n,v) ((c)->r[n]=uint64_t(v))
#define SET_GPR_U64(c,n,v) ((c)->r[n]=uint64_t(v))
#define SET_GPR_VEC(c,n,v) ((c)->r[n]=(v))
#define SLL32(a,b) (uint32_t(a)<<(b))
#define SRL32(a,b) (uint32_t(a)>>(b))
#define ADD32(a,b) (uint32_t(a)+uint32_t(b))

#define GPR_S32(c,n) int32_t((c)->r[n])
#define SRA32(v,n) (int32_t(v)>>(n))

#define SUB32(a,b) (uint32_t(a)-uint32_t(b))
