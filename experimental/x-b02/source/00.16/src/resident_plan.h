#pragma once
#include "hw_vram.h"
#include <bitset>

// The largest raster window is 1024x512. Guest addresses are in 8 KiB pages.
// A row gap may stay guest-owned even if two adjoining rows are dirty.
struct XbRect {
    int x=0,y=0,r=0,b=0;
    static XbRect from(const XbHwDraw& d){return {d.x,d.y,d.x+d.w,d.y+d.h};}
    XbRect merged(XbRect v) const{
        return {std::min(x,v.x),std::min(y,v.y),std::max(r,v.r),std::max(b,v.b)};
    }
    bool contains(XbRect v)const{return x<=v.x&&y<=v.y&&v.r<=r&&v.b<=b;}
};
struct XbPageSet {
    std::bitset<512> bits;
    bool overlaps(unsigned off,unsigned size)const{
        if(!size)return false;
        unsigned first=off/8192;
        uint64_t last=(uint64_t(off)+size-1)/8192;
        for(unsigned page=first;page<512 && page<=last;++page)if(bits[page])return true;
        return false;
    }
    bool add(unsigned base,unsigned stride,unsigned pageHeight,XbRect r){
        if(r.x<0||r.y<0||r.r<=r.x||r.b<=r.y||r.r>int(stride*64))return false;
        for(int row=r.y/int(pageHeight);row<=(r.b-1)/int(pageHeight);++row){
            unsigned first=base+row*stride+unsigned(r.x)/64;
            unsigned last=base+row*stride+unsigned(r.r-1)/64;
            if(last>=512)return false;
            for(auto p=first;p<=last;++p)bits.set(p);
        }
        return true;
    }
};
inline bool xbReadsZ(const GSContext& c){
    return (c.test&(1ull<<16)) && (((c.test>>17)&3)>1 || !(c.zbuf&(1ull<<32)));
}
inline bool xbWritesZ(const GSContext& c){return (c.test&(1ull<<16)) && !(c.zbuf&(1ull<<32));}
inline bool xbSameTargets(const GSContext& a,const GSContext& b){
    return a.frame.fbp==b.frame.fbp && a.frame.fbw==b.frame.fbw && a.frame.psm==b.frame.psm &&
        a.frame.fbmsk==b.frame.fbmsk && a.zbuf==b.zbuf && xbReadsZ(a)==xbReadsZ(b) &&
        xbWritesZ(a)==xbWritesZ(b) && a.xyoffset.ofx==b.xyoffset.ofx && a.xyoffset.ofy==b.xyoffset.ofy &&
        a.scissor.x0==b.scissor.x0 && a.scissor.x1==b.scissor.x1 &&
        a.scissor.y0==b.scissor.y0 && a.scissor.y1==b.scissor.y1;
}
struct XbTargetPages {
    XbPageSet color,depth;
    bool add(const XbHwDraw& d){
        const auto& c=d.ctx;const auto r=XbRect::from(d);
        auto next=*this;
        if(!next.color.add(c.frame.fbp,c.frame.fbw,xbIs16(c.frame.psm)?64:32,r))return false;
        if(xbReadsZ(c) && !next.depth.add(c.zbuf&511,c.frame.fbw,xbIs16((c.zbuf>>24)&15)?64:32,r))return false;
        if((next.color.bits & next.depth.bits).any())return false;
        *this=next;return true;
    }
};

// A flat sprite covering beyond all four clip edges overwrites every color
// sample even under edge rounding. Depth contents and stencil ownership persist.
inline bool xbOpaqueCover(const XbHwDraw& d){
    if(d.prim.type!=GS_PRIM_SPRITE || d.count!=2 || d.prim.tme || d.prim.abe || d.ctx.frame.psm!=GS_PSM_CT32 ||
       d.ctx.frame.fbmsk || (d.ctx.test&(1u<<14)) || ((d.ctx.test&1) && ((d.ctx.test>>1)&7)!=1) ||
       ((d.ctx.test&(1u<<16)) && ((d.ctx.test>>17)&3)!=1))return false;
    const auto& a=d.triangles[0][0];const auto& b=d.triangles[1][2];
    int ox=d.ctx.xyoffset.ofx>>4,oy=d.ctx.xyoffset.ofy>>4;
    return a.x-ox<=d.x-1 && a.y-oy<=d.y-1 && b.x-ox>=d.x+d.w+1 && b.y-oy>=d.y+d.h+1;
}
