"""Compare integrated quad copy against File #2 generated source on modeled RAM and scratchpad."""
from pathlib import Path
from tempfile import TemporaryDirectory
import subprocess
d=Path(__file__).resolve().parent
base=(d.parent/'00.06/check.py').read_text()
shim=base.split("shim=r'''",1)[1].split("'''",1)[0]
shim=shim.replace('R5900Context* c; int stopAfter=-1;', '''
    R5900Context* c; int stopAfter=-1;
    unsigned char scratch[16384]{};
    PS2Runtime& memory(){return *this;} uint8_t* getScratchpad(){return scratch;}
''')
shim+='''
#include <emmintrin.h>
constexpr uint32_t PS2_RAM_MASK=65535;
enum Metric {Quad,QuadFallback};int fallback=0;
struct XbTimer { XbTimer(Metric m){fallback+=m==QuadFallback;} };
bool xbFlag(const char*){return false;}
#define PTR(a) ((a)>=0x70000000?runtime->scratch+((a)&16383):rdram+((a)&65535))
#define READ128(a) _mm_loadu_si128((const __m128i*)PTR(a))
#define WRITE128(a,v) _mm_storeu_si128((__m128i*)PTR(a),v)
#define SET_GPR_VEC(c,n,v) _mm_storeu_si128((__m128i*)(c)->r[n],v)
#define GPR_VEC(c,n) _mm_loadu_si128((const __m128i*)(c)->r[n])
'''
name='sub_0015EDC8_0x15edc8'
ref=(d.parent/'local/generated/file2-v1.0.21-rc1/output'/(name+'.cpp')).read_text()
body=ref[ref.index('void '+name):ref.index('#include "ps2_plain_access_end.hpp"')]
body+='\n'.join(l for l in (d/'src/quad.cpp').read_text().splitlines() if not l.startswith('#include'))
body+='''
int main(){
 std::mt19937 rng(7);unsigned cases=0;
 for(unsigned sm:{0u,0x70000000u})for(unsigned dm:{0u,0x70000000u})
 for(int delta:{-64,0,16,256,4096})for(int n:{1,2,63,64,65,128})
 for(bool stop:{false,true}){
  R5900Context a{},b{};for(auto& reg:a.r)for(auto& lane:reg)lane=(uint64_t(rng())<<32)|rng();
  a.pc=0x15edc8;a.branch_pc=0x888;a.in_delay_slot=true;
  a.r[31][0]=0x234500;a.r[4][0]=sm+1024;a.r[5][0]=dm+1024+delta;a.r[6][0]=n;b=a;
  PS2Runtime x{&a},y{&b};for(auto& z:x.scratch)z=rng();memcpy(y.scratch,x.scratch,sizeof(y.scratch));
  std::vector<uint8_t> m(65536);for(auto& z:m)z=rng();auto v=m;
  if(stop)x.stopAfter=y.stopAfter=sm+2048;
  sub_0015EDC8_0x15edc8(m.data(),&a,&x);quad(v.data(),&b,&y);
  assert(a.pc==b.pc && a.branch_pc==b.branch_pc && a.in_delay_slot==b.in_delay_slot);
  assert(m==v && !memcmp(a.r,b.r,sizeof(a.r)) && !memcmp(x.scratch,y.scratch,sizeof(y.scratch)));
  ++cases;
 }
 assert(fallback==0);printf("%u guest quad-copy differential cases passed, including RAM/scratchpad, overlap and partial execution.\\n",cases);
}
'''
with TemporaryDirectory() as w:
 p=Path(w)/'check.cpp';p.write_text(shim+body)
 subprocess.run(['c++','-std=c++17','-O2',p,'-o',p.with_suffix('')],check=True)
 subprocess.run([p.with_suffix('')],check=True)
