#pragma once
#include <cstdint>
#include <cstring>
#include <cstddef>

// Only complete, ordinary GS draw/state packets may share a retirement boundary.
// Truncated GIF, transfers, SIGNAL/FINISH/LABEL and unknown A+D writes remain separate.
inline bool xbOrdinaryPacket(const uint8_t* data,size_t size){
    if(!size || size>65536 || (size&15))return false;
    size_t pos=0;
    while(pos<size){
        uint64_t tag,regs;
        memcpy(&tag,data+pos,8);memcpy(&regs,data+pos+8,8);pos+=16;
        unsigned count=tag&32767,nreg=(tag>>60)&15,fmt=(tag>>58)&3;
        if(fmt>1)return false;
        if(!nreg)nreg=16;
        size_t lanes=count*nreg,bytes=(lanes*(fmt?8:16)+15)&~size_t(15);
        if(bytes>size-pos)return false;
        for(unsigned i=0;i<nreg;++i){
            unsigned reg=(regs>>(i*4))&15;
            if(reg==11)return false;
            if(reg!=14)continue;
            if(fmt)return false;
            for(size_t j=i;j<lanes;j+=nreg){
                unsigned a=data[pos+j*16+8];
                // Context registers and vertex attributes only. Never transfer or signal.
                if(!(a<=0x0d || (a>=0x14&&a<=0x1c) || a==0x22 || a==0x3b ||
                    a==0x3d || (a>=0x40&&a<=0x4f)))return false;
            }
        }
        pos+=bytes;
    }
    return true;
}
