#pragma once
#include <cstdint>
#include <cstring>
#include <memory>
#include <new>
// One thread owns each cache. An exact register and dependency hit substitutes
// the complete CPU mesh kernel, including its original architectural residue.
template<class State> struct MeshPose {
    State before,after;
    alignas(16) uint8_t in[16384],out[16384];
    uint64_t reads=0,writes=0;
    unsigned pairs=0,target=0;
    template<class F> static void pages(uint64_t bits,F fn){
        while(bits){unsigned p=__builtin_ctzll(bits);fn(256*p);bits&=bits-1;}
    }
    bool restore(State& state,uint8_t* ram,unsigned budget,unsigned& pc,unsigned& consumed){
        if(!pairs || pairs>budget || memcmp(&before,&state,sizeof state))return false;
        bool equal=true;
        pages(reads,[&](unsigned off){if(equal)equal=!memcmp(in+off,ram+off,256);});
        if(!equal)return false;
        pages(writes,[&](unsigned off){memcpy(ram+off,out+off,256);});
        memcpy(&state,&after,sizeof state);pc=target;consumed=pairs;return true;
    }
    void retain(const State& original,const State& result,const uint8_t* ram,const uint8_t* scratch,
                uint64_t observed,uint64_t changed,unsigned end,unsigned count){
        reads=observed|changed;writes=changed;
        pages(reads,[&](unsigned off){memcpy(in+off,ram+off,256);});
        pages(writes,[&](unsigned off){memcpy(out+off,scratch+off,256);});
        memcpy(&before,&original,sizeof original);memcpy(&after,&result,sizeof result);
        target=end;pairs=count;
    }
};
