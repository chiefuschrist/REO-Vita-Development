#pragma once
#include "runtime/input/input.h"
#include <psp2/ctrl.h>
#include <vector>
inline std::vector<SceCtrlData> history;
inline int sampleResult=1;
inline uint64_t stamp=1;
int sceCtrlSetSamplingMode(int mode){assert(mode==SCE_CTRL_MODE_ANALOG);return 0;}
int sceCtrlPeekBufferPositive(int port,SceCtrlData* dest,int cap){
    assert(port==0 && cap>=int(history.size()));
    std::copy(history.begin(),history.end(),dest);
    return sampleResult<0?sampleResult:int(history.size());
}
inline void physical(unsigned buttons,unsigned lx=128,unsigned ly=128,unsigned rx=128,unsigned ry=128){
    SceCtrlData s{};s.timeStamp=stamp++;s.buttons=buttons;s.lx=lx;s.ly=ly;s.rx=rx;s.ry=ry;
    history.push_back(s);
    if(history.size()>8)history.erase(history.begin());
}
