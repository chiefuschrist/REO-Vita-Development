// The draw router and VRAM commit here are the same source compiled into the VPK.
// Replace only the Vita transport with an independent nearest-sampling model.
#include <mutex>
#include <vector>
#include <cstring>
#include <cassert>
#include <cstdio>
#include <cmath>
#define private public
#include "runtime/ps2_gs_gpu.h"
#undef private
#include "../src/ps2_gs_rasterizer.cpp"

bool xbFlag(const char*){return false;}
bool xbScenarioActive(){return false;}
GS::GS() = default;
GSContext& GS::activeContext(){return m_ctx[m_prim.ctxt];}
namespace resident_model{
bool overlapsTarget(unsigned,unsigned);
bool finishSeries(XbBoundary,bool);
void cpuBoundary(const GSContext&,const GSPrimReg&,int,int,int,int,unsigned,unsigned,const GSTexClutReg&);
void readStoreRegion(unsigned,unsigned,XbBoundary);
bool offerResident(const XbHwDraw&);
}
bool routeToResident=false;
bool firstMode=false;
bool xbGpuFirst(){return firstMode;}
bool xbLowCost(){return false;}
unsigned xbCacheMiB(){return 2;}
bool xbJoiningTarget(const GSContext&){return true;}
bool xbTargetTexture(unsigned,unsigned,unsigned,unsigned,XbTextureView&){return false;}
void xbCpuBoundary(const GSContext& c,const GSPrimReg& p,int x,int y,int r,int b,unsigned site,unsigned why,const GSTexClutReg& clut){
    if(routeToResident)resident_model::cpuBoundary(c,p,x,y,r,b,site,why,clut);
}
void xbReadRegion(unsigned off,unsigned bytes,XbBoundary reason){if(routeToResident)resident_model::readStoreRegion(off,bytes,reason);}
bool residentTest=false;
bool xbFlagCpuSprites(){return false;}
bool xbResidentMode(){return residentTest;}
bool xbResidentOverlap(unsigned a,unsigned n){return routeToResident && resident_model::overlapsTarget(a,n);}
void xbResidentFlush(XbBoundary r){if(routeToResident)resident_model::finishSeries(r,false);}
bool accel=false;
bool xbSpriteAccel(){return accel;}
bool stopped=false,enabled=false,injectBad=false;
unsigned sceneCount=0,maxBatch=0,failIndex=0;
bool nullScene=false;
const std::vector<uint8_t>* observed=nullptr;
const std::vector<uint8_t>* expectedAtFailure=nullptr;

bool xbRasterEnabled(){return enabled;}
bool xbIsGsWorker(){return true;}
void xbRasterTransportReport(){}
void reoRetailMark(const char* s){if(std::strstr(s,"GXM validation mismatch")){ assert(observed && *observed==*expectedAtFailure); }}
bool ps2GsWorkerStopRequested(){return stopped;}
void ps2GsRequestWorkerStop(){stopped=true;}
void ps2GsLatchBackendFailure(const char*){}
const uint32_t* xbRasterScene(const XbSprite* jobs,unsigned count){
    static uint32_t out[xbWidth*xbHeight];
    ++sceneCount;maxBatch=std::max(maxBatch,count);
    for(unsigned i=0;i<count;i++){
        const auto& j=jobs[i];
        for(int y=0;y<j.height;y++)for(int x=0;x<j.width;x++){
            uint32_t p=j.color;
            if(!j.texels.empty()){
                double u=(j.u0*(j.width-x-.5)+j.u1*(x+.5))/j.width;
                double v=(j.v0*(j.height-y-.5)+j.v1*(y+.5))/j.height;
                p=j.texels.at(int(std::floor(v*j.texHeight))*j.texWidth+int(std::floor(u*j.texWidth)));
                if(j.modulate)p=xbModulate(p,j.color);
            }
            out[(y+j.top)*xbWidth+x]=p;
        }
    }
    if(nullScene)return nullptr;
    if(injectBad){assert(failIndex<count);auto& probe=out[jobs[failIndex].top*xbWidth];
        probe=probe==0x80ffffff?0x7ffefefe:probe^0x01010101;}

    return out;
}
static std::vector<uint8_t> memory(){
    std::vector<uint8_t> b(4<<20);uint32_t seed=147;
    for(auto& v:b){seed=seed*1664525u+1013904223u;v=seed>>24;}
    return b;
}
static void draw(GS& gs,int kind){
    auto& c=gs.m_ctx[0];
    c={};c.scissor={3,70,2,48};c.frame={0,2,GS_PSM_CT32,0};c.zbuf=40;
    gs.m_prim={};gs.m_prim.type=GS_PRIM_SPRITE;gs.m_prim.fst=1;
    gs.m_vtxQueue[0]={};gs.m_vtxQueue[1]={};
    auto& a=gs.m_vtxQueue[0];auto& b=gs.m_vtxQueue[1];
    a.x=0;a.y=0;b.x=80;b.y=52;b.r=155;b.g=220;b.b=94;b.a=121;
    if(kind==-3){b.r=b.g=b.b=255;b.a=128;}
    if(kind==-1){gs.m_prim.abe=1;c.alpha=0x4000000064ull;}
    if(kind>0){
        gs.m_prim.tme=1;c.tex0.psm=GS_PSM_CT32;c.tex0.tbw=2;c.tex0.tbp0=100*32;
        c.tex0.tw=7;c.tex0.th=7;c.tex0.tfx=kind%4;c.tex0.tcc=1;
        unsigned scale=kind==13?4:kind==14?8:kind%3==1?2:1;
        if(kind==14)b.y=64;
        a.u=272;b.u=a.u+16*80/scale;a.v=64;b.v=a.v+16*int(b.y)/scale;
        if(kind%2)std::swap(a.u,b.u);
        if(kind%3)std::swap(a.v,b.v);
        if(kind==3)c.tex1=1<<5;
        if(kind==5){gs.m_prim.abe=1;c.alpha=0x6000000064ull;c.frame.fbmsk=0x88ff00f1;c.fba=1;}
        if(kind==6){c.test=1|(6<<1)|(85<<4)|(3<<12);c.frame.psm=GS_PSM_CT24;}
        if(kind==7)c.tex0.tbp0=0; // Source aliases framebuffer.
        if(kind==8)c.test=1ull<<14;
        if(kind==9)b.x=9; // Small draw.
        if(kind==10)gs.m_prim.fst=0;
        if(kind==11){c.tex0.psm=GS_PSM_T8;c.tex0.cbp=130*32;c.tex0.cpsm=GS_PSM_CT32;}
        if(kind==15){c.tex0.psm=GS_PSM_T8;c.tex0.cbp=0;c.tex0.cpsm=GS_PSM_CT32;}
        // Copy from the prior draw's destination into a disjoint framebuffer.
        if(kind==16){c.frame.fbp=100;c.tex0.tbp0=0;}
        if(kind==12){c.tex0.psm=GS_PSM_T4;c.tex0.cbp=130*32;c.tex0.cpsm=GS_PSM_CT32;}
    }
    gs.m_rasterizer.drawPrimitive(&gs);
}
#include "large_compare.inc"
#include "geometry.inc"
#include "workload.inc"
#include "hardware.inc"
#include "packet.inc"
#include "resident_model.inc"
#include "page_tests.inc"
int main(){
    // Force packet capture for the selectable model modes; normal dispatch is exercised separately.
    setenv("REO_GS_TRI_BATCH","1",1);
    pageTests();resident_model::run();resident_model::integration();packetTests();geometryTests();hardwareTests();workloadTests();
    auto seed=memory();
    for(int kind:{0,1,2,3,5,7,9,11,12,15}){
        auto ref=seed,result=seed;GS g{};g.m_vramSize=ref.size();enabled=false;
        g.m_vram=ref.data();draw(g,kind);
        residentTest=exerciseResidentSprites=true;g.m_vram=result.data();
        unsigned n=spriteJobs;draw(g,kind);
        assert(spriteJobs-n==unsigned(kind==0) && ref==result);
        residentTest=exerciseResidentSprites=false;
    }
    puts("PASS actual resident sprite admission, rectangle ownership and software replay for solid, CT32, indexed, alpha/blend and aliased inputs");
    for(int kind=0;kind<=16;++kind){
        auto a=seed,b=seed;
        GS gs{};gs.m_vramSize=a.size();gs.m_vram=a.data();enabled=false;draw(gs,kind);
        auto before=sceneCount;
        gs.m_vram=b.data();enabled=true;draw(gs,kind);
        assert(!stopped && a==b);
        assert((sceneCount>before)==(kind<7||(kind>=11&&kind!=15)));
    }
    auto a=seed,b=seed;GS gs{};gs.m_vramSize=a.size();
    gs.m_vram=a.data();enabled=false;draw(gs,0);draw(gs,0);
    gs.m_vram=b.data();enabled=true;ps2GsTriangleBatchBegin(&gs);
    draw(gs,0);draw(gs,0);assert(b==seed);ps2GsTriangleBatchEnd(&gs);
    assert(maxBatch>=2&&a==b);
    a=seed;b=seed;enabled=false;gs.m_vram=a.data();draw(gs,0);draw(gs,16);
    enabled=true;gs.m_vram=b.data();ps2GsTriangleBatchBegin(&gs);
    draw(gs,0);draw(gs,16);ps2GsTriangleBatchEnd(&gs);assert(a==b && !stopped);

    runLargeChecks();blendAndSampleChecks();
    for(int which=0;which<4;++which){
        // Synthetic process reset. Production never clears the quarantine latch.
        rasterQuarantined=false; accel=(which==2); enabled=false;
        a=b=seed;
        gs.m_vram=a.data();
        if(which<2){draw(gs,-1);draw(gs,-1);}
        else draw(gs,which==2?13:-3);
        draw(gs,16);
        gs.m_vram=b.data();enabled=true;injectBad=true;
        observed=&b;expectedAtFailure=&seed;failIndex=which==1?1:0;
        auto submitted=sceneCount,replayed=replayDraws.load();
        ps2GsTriangleBatchBegin(&gs);
        if(which<2){draw(gs,-1);draw(gs,-1);}
        else draw(gs,which==2?13:-3);
        // Queuing a dependent texture flushes the preceding jobs during admission.
        draw(gs,16);
        ps2GsTriangleBatchEnd(&gs);
        assert(!stopped && rasterQuarantined && a==b);
        assert(sceneCount==submitted+1 && replayDraws.load()-replayed==(which<2?2:1));
        injectBad=false;
    }
    rasterQuarantined=false;nullScene=true;accel=false;b=seed;gs.m_vram=b.data();
    draw(gs,0);assert(stopped && b==seed);
    puts("PASS entire VRAM and ordered CPU replay after first/second draw mismatch, later texture fallback, session quarantine, fatal scene failure");
}
