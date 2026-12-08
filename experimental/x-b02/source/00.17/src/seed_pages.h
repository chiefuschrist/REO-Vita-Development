#pragma once
// Canonical CPU views of 128 8-KiB depth pages. Compare all source bytes on
// each import. Color, transfer and palette aliases require no invalidation hook.
struct XbDepthPage {uint8_t raw[8192];uint32_t linear[2048];};
struct XbSeedCache {XbDepthPage* data=nullptr;unsigned keys[128]{};};
struct XbSeedCounts {unsigned hits=0,misses=0;};
inline bool xbSeedPages(const XbHwDraw& d,const XbDirtyTiles& tiles,bool color,bool depth,
                       uint32_t* seed,int cp,float* zbuf,uint8_t* stencil,int zp,
                       XbSeedCache& cache,XbSeedCounts& counts){
    const unsigned zfmt=(d.ctx.zbuf>>24)&15;
    if(d.ctx.frame.psm!=GS_PSM_CT32 || (depth && zfmt>1) || d.x<0 || d.y<0 || d.w<=0 || d.h<=0 ||
       ((d.x|d.w)&63) || ((d.y|d.h)&31) || d.h>512 || d.w>1024 || d.x+d.w>d.ctx.frame.fbw*64)return false;
    const uint32_t required=~0u>>(32-d.w/32);
    for(int y=0;y<d.h/32;++y)if((tiles.rows[y]&required)!=required)return false;
    unsigned first=d.y/32*d.ctx.frame.fbw+d.x/64,last=first+(d.h/32-1)*d.ctx.frame.fbw+d.w/64-1;
    const unsigned fb=d.ctx.frame.fbp,zb=unsigned(d.ctx.zbuf&511);
    if((color && fb+last>=d.size/8192)||(depth && zb+last>=d.size/8192))return false;
    const bool cacheable=depth && cache.data && last-first<128;
    std::array<XbSeedCounts,16> stats{};
    static const auto word=[]{
        std::array<unsigned short,2048> m{};
        for(unsigned y=0;y<32;++y)for(unsigned x=0;x<64;++x)m[y*64+x]=GSPSMCT32::addrPSMCT32(0,1,x,y);
        return m;
    }();
    auto work=[&](int from,int to){
      for(int top=(from+31)&~31;top<=to;top+=32){
        auto& count=stats[top/32];
        for(int left=0;left<d.w;left+=64){
          auto page=first+top/32*d.ctx.frame.fbw+left/64;
          auto slot=(zb+page)%128,key=1+(zb+page)*2+zfmt;
          auto* entry=cacheable?&cache.data[slot]:nullptr;
          auto* srcZ=depth?d.ram+(zb+page)*8192:nullptr;
          bool hit=entry && cache.keys[slot]==key && !memcmp(entry->raw,srcZ,8192);
          if(hit)++count.hits;else if(depth)++count.misses;
          if(entry && !hit){memcpy(entry->raw,srcZ,8192);cache.keys[slot]=key;}
          for(int y=0;y<32;++y){
            unsigned row=y*64,zi=(top+y)*zp+left;
            memset(stencil+zi,0,64);
            if(color){
                auto* src=d.ram+(fb+page)*8192;
                auto* dst=seed+(top+y)*cp+left;
                for(int x=0;x<64;x+=2)memcpy(dst+x,src+word[row+x],8);
            }
            if(hit){memcpy(zbuf+zi,entry->linear+row,256);continue;}
            uint32_t values[64];
            if(!depth)std::fill_n(values,64,hwDepthWithCoverage(0));
            else for(int x=0;x<64;++x){uint32_t z;memcpy(&z,srcZ+(word[row+x]^0x1800),4);
                values[x]=hwDepthWithCoverage(z&(zfmt?0xffffffu:~0u));}
            memcpy(zbuf+zi,values,256);if(entry)memcpy(entry->linear+row,values,256);
          }
        }
      }
    };
    if(d.w*d.h>=32768)xbRunTargetRows(d.h,work);else work(0,d.h-1);
    for(auto row:stats){counts.hits+=row.hits;counts.misses+=row.misses;}
    return true;
}
