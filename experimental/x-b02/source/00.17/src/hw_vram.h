#pragma once
#include "hw_pipeline.h"
#include "runtime/ps2_gs_psmct32.h"
#include "runtime/ps2_gs_psmct16.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <functional>
void xbRunTargetRows(int,const std::function<void(int,int)>&);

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
    template<class F> void range(const XbHwDraw& d,int first,int end,F& fn)const{
        for(int y=first;y<end;++y){
            auto bits=rows[y/32];
            while(bits){
                unsigned a=__builtin_ctz(bits), tail=~(bits>>a);
                unsigned b=tail?a+__builtin_ctz(tail):32;
                fn(y,int(a*32),std::min(d.w,int(b*32)));
                bits=b>=32?0u:bits&(~0u<<b);
            }
        }
    }
    template<class F> void spans(const XbHwDraw& d,F fn)const{range(d,0,d.h,fn);}
    template<class F> void bands(const XbHwDraw& d,bool independent,F fn)const{
        unsigned tiles=0;
        for(auto bits:rows)tiles+=__builtin_popcount(bits);
        if(!independent || tiles<32 || d.h<32){range(d,0,d.h,fn);return;}
        xbRunTargetRows(d.h,[&](int first,int last){range(d,first,last+1,fn);});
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
    // Validate before any guest write. Mutually disjoint page intervals guarantee that
    // independent display rows cannot alias color or depth words of another worker.
    unsigned firstPage=unsigned(d.y)/32*c.frame.fbw;
    unsigned endPage=unsigned(d.y+d.h-1)/32*c.frame.fbw+unsigned(d.x+d.w-1)/64+1;
    unsigned fb=c.frame.fbp,zb=c.zbuf&511;
    bool apart=!color16 && zmask!=65535 && d.x>=0 && d.y>=0 && d.x+d.w<=64*c.frame.fbw &&
       fb+endPage<=d.size/8192 && (!writeZ || (zb+endPage<=d.size/8192 &&
       (fb+endPage<=zb+firstPage || zb+endPage<=fb+firstPage)));
    std::array<unsigned,512> counts{};std::atomic<bool> valid{true};
    tiles.bands(d,apart,[&](int y,int a,int b){
        for(int x=a;x<b;++x){
            unsigned i=y*pitch+x;
            if((x&7)==0 && x+8<=b){
                uint64_t tag;memcpy(&tag,marks+i,8);
                if((tag&0xfefefefefefefefeull)!=0){valid=false;return;}
                if(!tag || !writeZ){x+=7;continue;}
            }
            if(marks[i]>1 || (marks[i] && writeZ && !(std::fabs(depths[i])<=1.f))){valid=false;return;}
        }
    });
    if(!valid)return false;
    tiles.bands(d,apart,[&](int y,int a,int b){
        for(int x=a;x<b;++x){
            unsigned i=y*pitch+x;
            if((x&7)==0 && x+8<=b){uint64_t tag;memcpy(&tag,marks+i,8);if(!tag){x+=7;continue;}}
            if(!marks[i])continue;
            ++counts[y];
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
    for(int y=0;y<d.h;++y)covered+=counts[y];
    return true;
}
