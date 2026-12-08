#pragma once
#include "runtime/input/pad2_rumble.h"
#include "pad_model.h"
namespace reo_source_instrumentation {
inline uint8_t& bankCell(uint8_t*,uint8_t* p){return *p;}
inline void copyBytes(void* d,const void* s,size_t n){memcpy(d,s,n);}
}
namespace reo_pad_tap {
inline std::atomic<bool> consume_right_stick{};
inline void publish(int,int,int,int,unsigned){}
inline int active_aim_left(){return -1;}
}
inline uint16_t pad2ButtonBit(const std::string& key){
    static const char* names[]={"SELECT","L3","R3","START","UP","RIGHT","DOWN","LEFT","L2","R2","L1","R1","TRIANGLE","CIRCLE","CROSS","SQUARE"};
    for(int i=0;i<16;++i)if(key==names[i])return 1u<<i;
    abort();
}
inline void makeRecord(uint8_t* rd,uint8_t* rec,const reo::DualShock2State& hostPad){
    uint16_t data=hostPad.buttons,pressed=~data;
#include "record.inc"
}
inline uint32_t rdramRead32(uint8_t* rd,uint32_t addr){return load<uint32_t>(rd,addr);}
inline void rdramWrite32(uint8_t* rd,uint32_t addr,uint32_t v){store(rd,addr,v);}
void reoRetailMark(const char*);
inline void dbc(uint8_t* rdram,uint32_t sendBuf,uint32_t recvBuf,uint32_t rpcNum){
    uint32_t sendSize=12,recvSize=0x210,socketId=0;
    reo::pad2::Output output{};
#include "dbc.inc"
}
