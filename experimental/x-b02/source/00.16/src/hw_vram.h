#pragma once
#include "hw_pipeline.h"
#include "runtime/ps2_gs_psmct32.h"
#include "runtime/ps2_gs_psmct16.h"
#include <algorithm>
#include <cmath>
#include <cstring>

// 32x32 SGX tiles. Only tiles intersecting an original triangle's bounds
// may contain rasterized samples. All spans are clipped to the resolved GS rectangle.
struct XbDirtyTiles{
    uint32_t rows[16]{};
    XbDirtyTiles()=default;
    explicit XbDirtyTiles(const XbHwDraw& d){
        const int ox=(d.ctx.xyoffset.ofx>>4)+d.x,oy=(d.ctx.xyoffset.ofy>>4)+d.y;
        auto tile=[](float value,int end){return std::clamp(int(std::floor(value/32)),0,end);};
        for(unsigned i=0;i<d.count;++i){
            const auto& v=d.triangles[i];
            int x=tile(std::min({v[0].x,v[1].x,v[2].x})-ox-1,(d.w-1)/32);
            int xx=tile(std::max({v[0].x,v[1].x,v[2].x})-ox+1,(d.w-1)/32);
            int y=tile(std::min({v[0].y,v[1].y,v[2].y})-oy-1,(d.h-1)/32);
            int yy=tile(std::max({v[0].y,v[1].y,v[2].y})-oy+1,(d.h-1)/32);
            uint32_t bits=(~0u<<x)&(~0u>>(31-xx));
            for(int row=y;row<=yy;++row)rows[row]|=bits;
        }
    }
    template<class F> void spans(const XbHwDraw& d,F fn)const{
        for(int y=0;y<d.h;++y){
            auto bits=rows[y/32];
            while(bits){
                unsigned a=__builtin_ctz(bits), tail=~(bits>>a);
                unsigned b=tail?a+__builtin_ctz(tail):32;
                fn(y,int(a*32),std::min(d.w,int(b*32)));
                bits=b>=32?0u:bits&(~0u<<b);
            }
        }
    }
};
// VitaSX2 validation of DF32M_S8 expects the sign bit set inside its scissor.
inline uint32_t hwDepthWithCoverage(uint32_t z){
    const float normalized=float(z)*0x1p-32f;
    uint32_t bits;memcpy(&bits,&normalized,4);
    return bits|0x80000000u;
}
inline unsigned hwColorOffset(const XbHwDraw& d,int x,int y){
    const auto& f=d.ctx.frame;
    if(f.psm==2)return GSPSMCT16::addrPSMCT16(f.fbp<<5,f.fbw,x,y);
    if(f.psm==10)return GSPSMCT16::addrPSMCT16S(f.fbp<<5,f.fbw,x,y);
    return GSPSMCT32::addrPSMCT32(f.fbp<<5,f.fbw,x,y);
}
inline unsigned hwZMask(unsigned fmt){return xbIs16(fmt)?0xffffu:fmt==1?0xffffffu:~0u;}
inline unsigned hwZOffset(const XbHwDraw& d,int x,int y){
    auto fmt=(d.ctx.zbuf>>24)&15;
    auto block=(d.ctx.zbuf&511)<<5;
    if(fmt==2)return GSPSMCT16::addrPSMZ16(block,d.ctx.frame.fbw,x,y);
    if(fmt==10)return GSPSMCT16::addrPSMZ16S(block,d.ctx.frame.fbw,x,y);
    return GSPSMCT32::addrPSMCT32((d.ctx.zbuf&511)<<5,d.ctx.frame.fbw,x,y)^0x1800u;
}
inline bool hwResolve(const XbHwDraw& d,const XbDirtyTiles& tiles,const uint32_t* pixels,
                      const float* depths,const uint8_t* marks,int pitch,unsigned& covered){
    const auto& c=d.ctx;
    const uint32_t keepColor=c.frame.fbmsk|(c.frame.psm==GS_PSM_CT24?0xff000000u:0u);
    const bool writeZ=(c.test&(1u<<16))&&!(c.zbuf&(1ull<<32));
    const uint32_t zmask=hwZMask((c.zbuf>>24)&15);
    const unsigned zBytes=zmask==0xffff?2:zmask==0xffffff?3:4;
    const bool color16=xbIs16(c.frame.psm);
    bool valid=true;
    tiles.spans(d,[&](int y,int a,int b){
        for(int x=a;x<b;++x){
            unsigned i=y*pitch+x;
            if(marks[i]>1 || (marks[i] && writeZ && !(std::fabs(depths[i])<=1.f))){valid=false;return;}
        }
    });
    if(!valid)return false;
    tiles.spans(d,[&](int y,int a,int b){
        for(int x=a;x<b;++x){
            unsigned i=y*pitch+x;
            if(!marks[i])continue;
            ++covered;
            if(keepColor!=~0u){
                auto off=hwColorOffset(d,d.x+x,d.y+y);
                uint32_t p=color16?xbPack16(pixels[i]):pixels[i];
                if(keepColor){uint32_t old=0;memcpy(&old,d.ram+off,color16?2:4);p=(old&keepColor)|(p&~keepColor);}
                memcpy(d.ram+off,&p,color16?2:4);
            }
            if(writeZ){
                auto zo=hwZOffset(d,x+d.x,y+d.y);
                float z=std::fabs(depths[i]);uint32_t old=0;memcpy(&old,d.ram+zo,zBytes);
                if(float(old&zmask)*0x1p-32f!=z){
                    uint32_t result=z>=1.f?zmask:std::min(zmask,uint32_t(z*0x1p32f));
                    memcpy(d.ram+zo,&result,zBytes);
                }
            }
        }
    });
    return true;
}
