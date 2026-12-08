#pragma once
#include <cstdint>
#include <cstring>
namespace xc {
inline bool meshLayout(uint64_t regs,unsigned nreg,unsigned format){
    const auto layout=regs&0xfff;
    return !format && nreg==3 && (layout==0x412 || layout==0x512);
}
inline unsigned word(const uint8_t* p){unsigned v;memcpy(&v,p,4);return v;}
template<class Vertex> bool unpackVertex(const uint8_t* p,bool xyzf,uint8_t fog,uint16_t u,uint16_t v,Vertex& out){
    memcpy(&out.s,p,4);memcpy(&out.t,p+4,4);memcpy(&out.q,p+8,4);
    if(out.q==0)out.q=1;
    out.r=p[16];out.g=p[20];out.b=p[24];out.a=p[28];
    out.x=float(word(p+32)&65535)/16;out.y=float(word(p+36)&65535)/16;
    out.z=xyzf?(word(p+40)>>4)&0xffffff:word(p+40);
    out.fog=xyzf?(word(p+44)>>4)&255:fog;out.u=u;out.v=v;
    return !(word(p+44)&0x8000);
}
}
