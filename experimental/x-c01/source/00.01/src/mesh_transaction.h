#pragma once
#include <cstdint>
#include <cstring>
// VU memory accesses arrive as aligned quads or aligned lanes within a quad.
class MeshTransaction {
    uint8_t* live;
    alignas(16) uint8_t local[16384];
    uint64_t dirty=0,observed=0;
public:
    MeshTransaction(uint8_t* p,bool sparse):live(p){
        if(!sparse){memcpy(local,p,sizeof local);dirty=~uint64_t(0);}
    }
    uint64_t writes() const{return dirty;}
    uint64_t reads() const{return observed;}
    const uint8_t* scratch() const{return local;}
    const uint8_t* read(unsigned offset){
        observed|=uint64_t(1)<<(offset/256);
        return ((dirty>>(offset/256))&1 ? local : live)+offset;
    }
    uint8_t* write(unsigned offset){
        uint64_t bit=uint64_t(1)<<(offset/256);
        if(!(dirty&bit)){memcpy(local+(offset&~255u),live+(offset&~255u),256);dirty|=bit;}
        return local+offset;
    }
    unsigned commit(){
        if(dirty==~uint64_t(0)){memcpy(live,local,sizeof local);return sizeof local;}
        unsigned bytes=0;
        while(dirty){unsigned page=__builtin_ctzll(dirty);dirty&=dirty-1;
            memcpy(live+page*256,local+page*256,256);bytes+=256;}
        return bytes;
    }
};
