"""Compile the candidate hook against a small register/guest RAM/dispatch fixture."""
from pathlib import Path
import subprocess
import tempfile

candidate = Path(__file__).resolve().parent
with tempfile.TemporaryDirectory() as tmp:
    p = Path(tmp)
    (p/'perf.h').write_text('bool xbFlag(const char*);\n')
    (p/'retail_boot_trace.h').write_text('void reoRetailMark(const char*);\n')
    (p/'Common.h').write_text(r'''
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
struct R5900Context { uint32_t pc; int64_t r[32]{}; };
struct PS2Runtime {
    using RecompiledFunction=void(*)(uint8_t*,R5900Context*,PS2Runtime*);
    std::map<unsigned,RecompiledFunction> table;
    bool hasFunction(unsigned pc) { return table.count(pc); }
    RecompiledFunction lookupFunction(unsigned pc) { return table.at(pc); }
    void registerFunction(unsigned pc,RecompiledFunction f) { table[pc]=f; }
};
#define GPR_U32(c,n) (uint32_t((c)->r[n]))
#define SET_GPR_S32(c,n,value) ((c)->r[n]=int32_t(value))
inline uint32_t read32(uint8_t* p) { uint32_t v; std::memcpy(&v,p,4); return v; }
inline void write32(uint8_t* p,uint32_t v) { std::memcpy(p,&v,4); }
#define READ8(a) (rdram[a])
#define READ32(a) read32(rdram+(a))
#define WRITE32(a,v) write32(rdram+(a),v)
''')
    (p/'check.cpp').write_text(r'''
#include "Common.h"
#include "card_boot.h"
bool mode=false;
bool xbFlag(const char*) { return mode; }
void reoRetailMark(const char*) {}
unsigned scans=0;
void base(uint8_t*,R5900Context* c,PS2Runtime*) {
    if(c->pc==0x14c340) { ++scans; c->r[2]=77; }
    c->pc=GPR_U32(c,31);
}
int main(int argc,char**) {
    mode=argc==2;
    PS2Runtime rt;
    for(unsigned pc:{0x1483c0,0x14ec60,0x14f100,0x153d20,0x183cc8,0x184948,0x1843a0,
                     0x183f50,0x146470,0x14c340,0x14cf30,0x185cd8,0x12e118,0x12ff88,0x131148,0x15cd70})
        rt.registerFunction(pc,base);
    xbInstallCardBoot(rt);
    std::vector<uint8_t> bank(0x2000000);
    auto* rdram=bank.data();
    constexpr unsigned p=0x600000, result=0x303234;
    R5900Context c{};
    auto call=[&](unsigned pc,unsigned ra) {
        c.pc=pc;c.r[31]=ra;
        rt.lookupFunction(pc)(rdram,&c,&rt);
        assert(c.pc==ra);
    };
    WRITE32(0x303680,p); WRITE32(p+0xec,0x700000);WRITE32(p+0x2c,8);
    READ8(p+1)=1;READ8(p+2)=1;WRITE32(result,0x12345678);
    auto args=[&]{c.r[4]=0;c.r[5]=0x700000;c.r[6]=1;c.r[16]=p;};
    args();call(0x14c340,0x14f644); // unarmed
    c.r[4]=c.r[5]=0;call(0x14ec60,0x1484e0);
    args();call(0x14c340,0x14f648); // different caller
    WRITE32(0x3032dc,3);call(0x14c340,0x14f644); // already pending
    WRITE32(0x3032dc,0);c.r[16]=0xfffffff0;call(0x14c340,0x14f644);
    args();READ8(p+2)=4;call(0x14c340,0x14f644);
    READ8(p+2)=1;c.r[6]=0;call(0x14c340,0x14f644);
    assert(scans==6 && READ32(result)==0x12345678);
    args();call(0x14c340,0x14f644);
    assert(scans==(mode?6:7) && c.r[2]==(mode?-254:77));
    assert(READ32(result)==(mode?uint32_t(-254):0x12345678u));
    assert(READ32(0x3032dc)==0 && READ8(p+2)==1 && READ32(p+0x2c)==8);
    c.r[4]=c.r[5]=0;call(0x14ec60,0x1484e0);
    args();call(0x14c340,0x14f644);
    assert(scans==(mode?7:8) && c.r[2]==77);
    printf("Actual hook, flag %s: six guard misses delegated; matched call %s; later call delegated.\n",
           mode?"on":"off",mode?"published -254 once":"delegated");
}
''')
    exe=p/'check'
    subprocess.run(['clang++','-std=c++20','-I'+str(p),'-I'+str(candidate/'src'),
                    candidate/'src/card_boot.cpp',p/'check.cpp','-o',exe],check=True)
    for args in ([],['flag']): subprocess.run([exe,*args],check=True)
