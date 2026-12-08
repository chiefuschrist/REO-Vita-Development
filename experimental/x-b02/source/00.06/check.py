"""Host differential check of the actual two function bodies with a small guest RAM/scheduler model."""
from pathlib import Path
import subprocess, tempfile
d=Path(__file__).resolve().parent
gen=d.parent/'local/generated/file2-v1.0.21-rc1/output'
shim=r'''
#include <algorithm>
#include <atomic>
#include <cassert>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>
#include <stdexcept>
#include <random>
struct R5900Context { uint64_t r[32][2]; uint32_t pc,branch_pc; bool in_delay_slot; };
#define GPR_U64(c,rn) ((rn)==0 ? 0ull : (c)->r[rn][0])
#define GPR_S64(c,rn) int64_t(GPR_U64(c,rn))
#define GPR_U32(c,rn) uint32_t(GPR_U64(c,rn))
#define SET_GPR_U64(c,rn,v) ((c)->r[rn][0]=uint64_t(v))
#define SET_GPR_S64 SET_GPR_U64
#define SET_GPR_S32(c,rn,v) SET_GPR_U64(c,rn,int64_t(int32_t(v)))
#define SET_GPR_U32 SET_GPR_S32
#define ADD32(a,b) uint32_t((a)+(b))
#define SRL32(a,b) (uint32_t(a)>>(b))
constexpr uint32_t PS2_RAM_SIZE=65536,ps2RamBackingBytes=PS2_RAM_SIZE;
bool ps2PathWatchIntersects(uint32_t addr,uint32_t length){return addr<=60000 && uint64_t(addr)+length>60000;}
#define READ8(a) rdram[(a)&65535]
#define WRITE8(a,v) rdram[(a)&65535]=(v)
namespace reo_parent_natural {std::atomic<size_t> actualOwnerBindingCount; [[noreturn]] void refuseUnguardedSource(uint32_t){throw std::runtime_error("owner");}}
struct PS2Runtime {
    R5900Context* c; int stopAfter=-1;
    bool shouldPreemptGuestExecution(){return stopAfter>=0 && GPR_U32(c,4)>=uint32_t(stopAfter);}
    template<class T> void registerFunction(uint32_t,T){}
};
void reoRetailMark(const char*){}
'''
names=['sub_001DC4B0_0x1dc4b0','sub_001DCAB0_0x1dcab0']
s=shim
for name in names:
    f=(gen/(name+'.cpp')).read_text()
    s+=f[f.index('void '+name):f.index('#include "ps2_plain_access_end.hpp"')]
s+='\n'.join(l for l in (d/'src/texture_hotpaths.cpp').read_text().splitlines() if not l.startswith('#include'))
s+=r'''
int main(){
 std::mt19937 rng(111);
 unsigned cases=0;
 auto check=[&](bool alpha,uint32_t base,int64_t arg5,int64_t arg6,int stop,bool force,bool fallback){
   originals=force;
   R5900Context a{},b{}; for(auto& reg:a.r) for(auto& lane:reg)lane=(uint64_t(rng())<<32)|rng();
   a.pc=alpha?0x1dcab0:0x1dc4b0; a.branch_pc=0x555; a.in_delay_slot=true;
   a.r[4][0]=base;a.r[5][0]=arg5;a.r[6][0]=arg6;a.r[31][0]=0x101010;
   b=a; std::vector<uint8_t> x(65536),y; for(unsigned i=0;i<x.size();i++)x[i]=(i/4+i%4)&255; y=x;
   auto& t=alpha?conversions:copies; auto fc=t.fallbacks.load(); auto units=t.units.load();
   PS2Runtime ax{&a,stop},by{&b,stop};
   auto original=alpha?sub_001DCAB0_0x1dcab0:sub_001DC4B0_0x1dc4b0;
   original(x.data(),&a,&ax); (alpha?convertAlpha:copyForward)(y.data(),&b,&by);
   auto match=[&]{assert(x==y);assert(!memcmp(a.r,b.r,sizeof(a.r)));assert(a.pc==b.pc && a.branch_pc==b.branch_pc && a.in_delay_slot==b.in_delay_slot);};
   match(); assert(t.fallbacks.load()==fc+unsigned(fallback||force));
   assert(t.units.load()-units==(uint32_t(a.r[4][0])-base)/(alpha?4:1));
   if (stop>=0 && a.pc!=0x101010){ax.stopAfter=by.stopAfter=-1; original(x.data(),&a,&ax); original(y.data(),&b,&by); match();assert(a.pc==0x101010);}
   ++cases;
 };
 for(int count:{-3,0,1,15,1023,1024,1025,3001})
   for(int delta:{-1200,-7,0,1,77,9000})
      check(false,5000+delta,5000,count,-1,false,count<=0);
 for(int w:{-1,0,1,2,255,256,257,511})
   for(int h:{-1,0,1,3,7})check(true,1201,w,h,-1,false,w<=0||h<=0);
 check(false,1200,200,2049,2224,false,false);
 check(true,1200,515,3,2224,false,false);
 check(true,1200,515,3,1200,false,false);
 check(true,1200,515,3,3260,false,false);
 for(bool alpha:{false,true}){
   check(alpha,59999,alpha?4:40,5,-1,false,true);
   check(alpha,65534,alpha?4:40,5,-1,false,true);
   check(alpha,4000,alpha?10:100,10,-1,true,true);
 }
 printf("%u differential cases passed (memory, GPRs, PC, branch state, fallback and work counters; interrupted cases resumed).\n",cases);
}
'''
with tempfile.TemporaryDirectory() as work:
    p=Path(work)/'check.cpp';p.write_text(s)
    subprocess.run(['c++','-std=c++17','-O2',p,'-o',p.with_suffix('')],check=True)
    subprocess.run([p.with_suffix('')],check=True)
