#pragma once
#include "mesh_stream.h"
#include <array>
#include <mutex>
#include <algorithm>
namespace xc {
// FIFO remains the authority for drawing. Cache entries carry no draw-order,
// framebuffer, CLUT or texture state. Exact byte comparison admits a handoff.
struct Prepared {
    float x,y,s,t,q;
    uint32_t zword,control;
    uint8_t rgba[4];
    void import(const uint8_t* p){
        memcpy(&s,p,4);memcpy(&t,p+4,4);memcpy(&q,p+8,4);if(q==0)q=1;
        for(unsigned c=0;c<4;++c)rgba[c]=p[16+4*c];
        x=float(word(p+32)&65535)/16;y=float(word(p+36)&65535)/16;
        zword=word(p+40);control=word(p+44);
    }
    template<class Vertex> bool apply(bool xyzf,unsigned fog,unsigned u,unsigned v,Vertex& out) const{
        out.x=x;out.y=y;out.s=s;out.t=t;out.q=q;out.r=rgba[0];out.g=rgba[1];out.b=rgba[2];out.a=rgba[3];
        out.z=xyzf?(zword>>4)&0xffffff:zword;out.fog=xyzf?(control>>4)&255:fog;
        out.u=u;out.v=v;return !(control&0x8000);
    }
};
struct ModelBridge {
    struct Entry {unsigned count=0;uint8_t raw[48*256];Prepared vertices[256];};
    Entry entries[16]{};std::mutex mutex;
    unsigned index(const uint8_t* p,unsigned count){
        unsigned h=word(p)^word(p+16)^word(p+32)^word(p+48*count-8)^count;
        return (h^(h>>16)^(h>>8))&15;
    }
    bool publish(const uint8_t* p,unsigned count){
        if(!count || count>256)return false;
        std::unique_lock<std::mutex> lock(mutex,std::try_to_lock);if(!lock)return false;
        auto& e=entries[index(p,count)];
        if(e.count==count && !memcmp(e.raw,p,48*count))return true;
        e.count=count;memcpy(e.raw,p,48*count);
        for(unsigned i=0;i<count;++i)e.vertices[i].import(p+i*48);
        return true;
    }
    bool take(const uint8_t* p,unsigned count,Prepared* out){
        if(!count || count>256)return false;
        std::unique_lock<std::mutex> lock(mutex,std::try_to_lock);if(!lock)return false;
        auto& e=entries[index(p,count)];
        if(e.count!=count || memcmp(e.raw,p,48*count))return false;
        std::copy_n(e.vertices,count,out);return true;
    }
};
inline ModelBridge bridge;
}
