#pragma once
class PS2Runtime;
bool xbFastBoot();
void xbInstallMovieBoot(PS2Runtime&);
inline bool xbShortenSplash(unsigned prior,unsigned stage,unsigned value){
    return stage>=7 && stage<=11 && prior==stage-1 && value==128;
}
inline unsigned xbSplashPc(unsigned stage){
    constexpr unsigned addresses[]={0x1485a8,0x14860c,0x148670,0x1486d4,0x148738};
    return addresses[stage-7];
}
