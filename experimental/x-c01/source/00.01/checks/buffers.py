"""Validate production vertex packing, indexed reuse and immutable mapped storage on the host."""
from pathlib import Path
import subprocess, tempfile
root=Path(__file__).resolve().parents[1]
src=(root/'src/hw_gxm.inc').read_text()
pack=src[src.index('    const bool indexed='):src.index('    SceGxmTexture tex{},background{};')]
code=r'''
#include "mesh_metrics.h"
#include <algorithm>
#include <array>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <vector>
struct GSVertex {float x,y;unsigned z;float q,s,t;uint16_t u,v;uint8_t r,g,b,a;};
using XbTri=std::array<GSVertex,3>;
struct TfxVertex {float xy[2],depth,q,st[2],uv[2],color[4];};
struct MappedBlock{void* base;};
enum {SCE_KERNEL_MEMBLOCK_TYPE_USER_CDRAM_RW,SCE_GXM_MEMORY_ATTRIB_READ};
struct Context{struct{int ofx,ofy;}xyoffset;};struct State{bool iip;};struct Texture{unsigned width,height;};
struct XbHwDraw {Context ctx;int x,y,w,h;Texture* texture;unsigned count;XbTri* triangles;State* states;State prim;};
int AllocateMappedBlock(const char*,int,unsigned size,int,MappedBlock* b){
 alignas(64) static unsigned char mem[1<<20];assert(size<=sizeof mem);b->base=mem;return 0;
}
bool xbFlag(const char*){return true;}
#include "mesh_buffers.inc"
using Logical=std::vector<TfxVertex>;
Logical packed(XbHwDraw& d,unsigned zmask,bool probe,TfxVertex*& address){
 static TfxVertex temp[600];static uint16_t idx[600];auto vs=temp;auto indices=idx;
 bool live=true;auto& c=d.ctx;
''' + pack + r'''
 address=vs;Logical r;for(unsigned i=0;i<3*d.count;++i)r.push_back(vs[indices[i]]);
 return r;
}
int main(){
 XbTri tris[12]{};State states[12]{};Texture tex{128,256};
 GSVertex source[14]{};for(unsigned i=0;i<14;++i){auto& v=source[i];v.x=i*0.25f;v.y=i*1.5f;v.z=i*72000;v.q=1.f/(i+1);v.s=i*.01f;v.t=i*.02f;v.r=i+2;v.a=128;v.u=i*91;v.v=i*312;}
 for(unsigned i=0;i<12;++i){tris[i]={source[i],source[i+1],source[i+2]};states[i].iip=(i%4)!=3;}
 XbHwDraw d{{{32,64}},0,0,320,240,&tex,12,tris,states,{}};
 TfxVertex* addr=nullptr;TfxVertex* locked=nullptr;Logical original;unsigned cases=0;
 for(int variant=0;variant<70;++variant){
   if(variant==1)tris[1][0].r^=7;
   if(variant==2)states[0].iip=false;
   if(variant==3)tex.width=64;
   d.x=variant>3?variant:0;
   unsigned mask=variant>1?0xffffff:0xffff;
   auto expected=packed(d,mask,true,addr);
   for(int repeat=0;repeat<3;++repeat){
     auto got=packed(d,mask,false,addr);
     assert(!memcmp(expected.data(),got.data(),got.size()*sizeof(TfxVertex)));++cases;
   }
   if(variant==0){locked=addr;original.assign(locked,locked+3);}
   assert(!memcmp(locked,original.data(),3*sizeof(TfxVertex)));
 }
 assert(xc::bufferInsert==64 && xc::bufferHit && xc::indexReuse);
 printf("PASS %u expanded-index comparisons, flat/Gouraud, full-key rejection, immutable lifetime, 64-slot saturation and streaming fallback; %u immutable hits.\n",cases,xc::bufferHit.load());
}
'''
with tempfile.TemporaryDirectory() as tmp:
 d=Path(tmp); (d/'check.cpp').write_text(code)
 subprocess.run(['clang++','-O2','-std=c++20','-I'+str(root/'src'),d/'check.cpp','-o',d/'check'],check=True)
 subprocess.run([d/'check'],check=True)
