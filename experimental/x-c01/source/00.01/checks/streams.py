"""Run the new ordered stream reader against the baseline packed-register and assembly code."""
from pathlib import Path
import re,subprocess,tempfile
out=Path(__file__).resolve().parents[1]
old=(out.parent/'X-B02/00.17/src/ps2_gs_gpu.cpp').read_text()
new=(out/'src/ps2_gs_gpu.cpp').read_text()
fast=new[new.index('        if(xcNative() && xbGpuFirst()'):new.index('        uint8_t regs[16];',new.index('        if(xcNative() && xbGpuFirst()'))]
wr=old[old.index('    case 0x01:',old.index('void GS::writeRegisterPacked')):old.index('    case 0x0A:',old.index('void GS::writeRegisterPacked'))]
kick=old[old.index('    int needed =',old.index('void GS::vertexKick')):old.index('void GS::processImageData',old.index('void GS::vertexKick'))]
code=r'''
#include "model_bridge.h"
#include "mesh_metrics.h"
#include <cassert>
#include <vector>
#include <random>
#include <cstdio>
using namespace std;
#define PS2_IF_AGRESSIVE_LOGS(...)
enum {GS_PRIM_POINT,GS_PRIM_LINE,GS_PRIM_LINESTRIP,GS_PRIM_TRIANGLE,GS_PRIM_TRISTRIP,GS_PRIM_TRIFAN,GS_PRIM_SPRITE,Raster};
struct XbTimer{XbTimer(int){}};
bool xbFlag(const char*){return true;} bool xbGpuFirst(){return true;}bool xbIsGsWorker(){return true;}
bool publicationProbeEnabled(){return false;}bool ps2GsWorkerStopRequested(){return false;}
atomic<unsigned> g_gsPrimitivesDrawn;
struct GSVertex{float x,y;uint32_t z;uint8_t r,g,b,a;float q,s,t;uint16_t u,v;uint8_t fog;};
struct GSPrimReg{int type;};struct GSContext{};
struct GS{
 GSVertex m_vtxQueue[3]{};int m_vtxCount=0,m_vtxIndex=0;
 GSPrimReg m_prim{};float m_curQ=1,m_curS=0,m_curT=0;uint8_t m_curR=0,m_curG=0,m_curB=0,m_curA=0,m_curFog=99;
 uint16_t m_curU=234,m_curV=564;enum{kMaxVerts=3};GSContext ctx;
 GSContext& activeContext(){return ctx;}
 struct Rasterizer {vector<array<GSVertex,3>> seen;void drawPrimitive(GS* g){
 array<GSVertex,3> a;memcpy(a.data(),g->m_vtxQueue,sizeof a);seen.push_back(a);}} m_rasterizer;
 void vertexKick(bool drawing);
 void reg(unsigned reg,uint64_t lo,uint64_t hi){switch(reg){
''' + wr + r''' }}
 bool run(bool native,const uint8_t* data,unsigned nloop,uint64_t tagHi){
 unsigned sizeBytes=nloop*48,offset=0,nreg=3,flg=0;
 do{if(native){
''' + fast.replace('if(ps2GsWorkerStopRequested())return;','if(ps2GsWorkerStopRequested())return false;') + r''' }
 for(unsigned i=0;i<nloop;++i)for(unsigned j=0;j<3;++j){uint64_t lo,hi;memcpy(&lo,data+offset,8);memcpy(&hi,data+offset+8,8);reg((tagHi>>(4*j))&15,lo,hi);offset+=16;}
 }while(false);return offset==sizeBytes;}
};
void GS::vertexKick(bool drawing){++m_vtxCount;++m_vtxIndex;
''' + kick + r'''
bool xcAppendMeshTriangle(GS*,const GSContext&,const GSPrimReg&,const GSVertex*){return false;}
int main(){mt19937 rng(321);unsigned cases=0;
 for(unsigned layout:{0x412,0x512})for(int type:{3,4,5})for(unsigned start:{0,1,2}){
  GS a{},b{};a.m_prim.type=b.m_prim.type=type;a.m_vtxCount=b.m_vtxCount=start;
  for(unsigned n:{1,2,3,4,31,90,256,257}){
   vector<uint8_t> p(n*48);for(auto& v:p)v=rng(); if(n%2==0)xc::bridge.publish(p.data(),n);
   assert(a.run(true,p.data(),n,layout) && b.run(false,p.data(),n,layout));
   assert(a.m_vtxIndex==b.m_vtxIndex && a.m_vtxCount==b.m_vtxCount && !memcmp(a.m_vtxQueue,b.m_vtxQueue,sizeof a.m_vtxQueue));
   auto& x=a.m_rasterizer.seen;auto& y=b.m_rasterizer.seen;assert(x.size()==y.size());if(x.size())assert(!memcmp(x.data(),y.data(),x.size()*sizeof(x[0])));
   assert(!memcmp(&a.m_curQ,&b.m_curQ,3*sizeof(float)) && !memcmp(&a.m_curR,&b.m_curR,5));++cases;
  }
 }
 printf("PASS %u ordered mesh streams against original packed-register and vertex-kick implementation; list/strip/fan, ADC, split queues, prepared and unmatched vertices.\n",cases);}
'''
with tempfile.TemporaryDirectory() as tmp:
 p=Path(tmp);(p/'test.cpp').write_text(code)
 subprocess.run(['clang++','-O2','-std=c++20','-I'+str(out/'src'),p/'test.cpp','-o',p/'test'],check=True)
 subprocess.run([p/'test'],check=True)
