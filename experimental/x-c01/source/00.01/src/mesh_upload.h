#pragma once
#include <cstdint>
#include <cstring>
#include <memory>
#include <new>
namespace xc {
// Decode a reusable attribute stream before the generic field-by-field VIF loop.
// Mask/row/fill operations remain with VIF. Missing components preserve live lanes.
struct Attributes {
    struct Entry {unsigned format=0,count=0;uint8_t raw[4096];uint32_t lane[256][4];};
    Entry slots[16]{};
    bool upload(uint8_t* vu,const uint8_t* src,unsigned n,unsigned components,unsigned vl,
                bool us,unsigned base,unsigned cl,unsigned wl,bool& hit){
        if(n<3 || n>256 || components<2 || components>4 || vl>2 || !wl || cl<wl ||
           (components==4 && vl==0 && cl==wl))return false;
        unsigned end=base+(n-1)/wl*cl+(n-1)%wl;
        if(end>=1024)return false;
        unsigned width=4>>vl,bytes=n*components*width;
        auto a=reinterpret_cast<uintptr_t>(vu),b=reinterpret_cast<uintptr_t>(src);
        if(b>=a?b-a<16384:a-b<bytes)return false;
        unsigned key=components+(vl<<3)+(unsigned(us)<<5);
        unsigned hash=n*31+key;for(unsigned i:{0u,bytes/2,bytes-1})hash=hash*33+src[i];
        auto& e=slots[(hash^(hash>>8))&15];
        hit=e.count==n && e.format==key && !memcmp(e.raw,src,bytes);
        if(!hit){
            memcpy(e.raw,src,bytes);e.count=n;e.format=key;
            for(unsigned i=0;i<n;++i)for(unsigned j=0;j<components;++j){
                uint32_t v=0;memcpy(&v,src+(i*components+j)*width,width);
                if(!us && width==1)v=uint32_t(int8_t(v));
                if(!us && width==2)v=uint32_t(int16_t(v));
                e.lane[i][j]=v;
            }
        }
        if(components==4 && cl==wl)memcpy(vu+16*base,e.lane,n*16);
        else for(unsigned i=0;i<n;++i)memcpy(vu+16*(base+i/wl*cl+i%wl),e.lane[i],components*4);
        return true;
    }
};
}
