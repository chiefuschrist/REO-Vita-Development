#pragma once
#include "runtime/ps2_gs_gpu.h"
#include "geometry.h"
#include <array>
using XbTri=std::array<GSVertex,3>;
struct XbDrawState {
    uint64_t alpha,fba;
    bool iip,abe;
    bool operator==(const XbDrawState&)const=default;
    void apply(GSContext& c,GSPrimReg& prim)const{c.alpha=alpha;c.fba=fba;prim.iip=iip;prim.abe=abe;}
};
struct XbHwDraw {
    uint8_t* ram;unsigned size;
    const GSContext& ctx;
    const GSPrimReg& prim;
    bool pabe;
    const XbTri* triangles;unsigned count;
    int x,y,w,h;
    const XbTextureView* texture;
    const XbDrawState* states=nullptr;
    GS* owner=nullptr;
    GSTexaReg texa{};
    GSTexClutReg clut{};
    void (*replay)(const XbHwDraw&)=nullptr;
};
enum class XbGpuResult { Declined, Committed, Failed };
XbGpuResult xbHwDraw(const XbHwDraw&);

// Return the TFX alpha comparison for a representable single pass. Masked
// depth makes several AFAIL configurations equivalent to KEEP or ALWAYS.
inline bool xbIs16(unsigned fmt){return fmt==2 || fmt==10;}
inline uint32_t xbExpand16(uint32_t p){
    return ((p&31)<<3)|((p&0x3e0)<<6)|((p&0x7c00)<<9)|((p&0x8000)<<16);
}
inline uint16_t xbPack16(uint32_t p){
    return ((p>>3)&31)|((p>>6)&0x3e0)|((p>>9)&0x7c00)|((p>>16)&0x8000);
}
inline int xbSinglePassTest(const GSContext& c){
    const int test=(c.test&1)?(c.test>>1)&7:1;
    const unsigned fail=(c.test>>12)&3;
    if(test==1 || !fail)return test;
    bool writeZ=(c.test&(1u<<16)) && !(c.zbuf&(1ull<<32));
    if(writeZ)return -1;
    unsigned alphaMask=xbIs16(c.frame.psm)?0x8000u:0xff000000u;
    if(fail==1 || (fail==3 && (c.frame.fbmsk&alphaMask)==alphaMask))return 1;
    return fail==2?test:-1;
}

void xbCpuBoundary(const GSContext&,const GSPrimReg&,int,int,int,int,unsigned,unsigned,const GSTexClutReg& = {});
bool xbJoiningTarget(const GSContext&);
