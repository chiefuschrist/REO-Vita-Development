// Exercise the candidate's real capture format and player with deterministic GS transport.
#include <algorithm>
#include <array>
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <memory>
#include <string>
#include <type_traits>
#include <vector>
struct GsDisplayCapture {bool valid{};uint64_t pmode{},smode2{},dispfb1{},dispfb2{},display1{},display2{},bgcolor{},tick{};};
struct GsQueueItem {bool isPacket{},control{},isDisplayCapture{};uint32_t path{},reg{};uint64_t value{};GsDisplayCapture display{};std::vector<uint8_t> data;};
struct PacketFollowers {unsigned count=0;std::array<GsQueueItem,7> items;};
PacketFollowers* t_followers=nullptr;
const GsDisplayCapture* t_displayCapture=nullptr;
uint64_t capturedScan=0,kicks=0,clockUs=0;
uint64_t xbKickCount(){return kicks;}
uint64_t sceKernelGetProcessTimeWide(){return ++clockUs;}
bool xbFlag(const char* name){return !strcmp(name,"capture-gs");}
bool xbScenarioActive(){return true;}
bool xbResidentMode(){return true;}
enum class XbBoundary {Reset};
void xbResidentFlush(XbBoundary){}
void xbRasterTransportReport(){}
void reoRetailMark(const char* s){puts(s);}
int xbFlipScan(uint64_t){return 1;}
void xbSoftwareScan(){}
bool xbPresent(const uint32_t*,uint32_t,uint32_t){return true;}
struct GS {
    std::vector<uint8_t> vram=std::vector<uint8_t>(4<<20);
    unsigned int draws=0,markers=0;
    void latchHostPresentationFrame();
    bool copyLatchedHostPresentationFrame(std::vector<uint8_t>& px,uint32_t& w,uint32_t& h){w=h=1;px.assign(4,1);return true;}
    void processGIFPacket(const uint8_t* p,uint32_t n){
        for(unsigned i=0;i<n;++i)vram[i]^=p[i];
        ++kicks;++draws;
        if(t_followers){auto* followers=t_followers;t_followers=nullptr;
            for(unsigned i=0;i<followers->count;++i){const auto& b=followers->items[i].data;processGIFPacket(b.data(),b.size());}}
    }
    void writeRegister(uint32_t a,uint64_t v){vram[a]=uint8_t(v);}
};
#include "../src/workload.inc"
void GS::latchHostPresentationFrame(){
    if(snapshotIO){snapshotIO->bytes(vram.data(),vram.size());return;}
    if(requestEndHash){endVramHash=2166136261u;for(auto b:vram){endVramHash^=b;endVramHash*=16777619u;}return;}
    assert(t_displayCapture && t_displayCapture->tick==96);++markers;
}
int main(){
    std::filesystem::create_directories("ux0:data/REOXRT001");
    GS retail;retail.vram[999]=57;
    GsQueueItem initial;initial.isPacket=true;initial.path=2;initial.data.assign(32,53);
    PacketFollowers group;group.count=1;group.items[0].data.assign(16,201);
    captureItem(&retail,initial,group);kicks=80;captureItem(&retail,initial,group);
    assert(recording.file);t_followers=&group;retail.processGIFPacket(initial.data.data(),initial.data.size());
    GsQueueItem reg;reg.reg=112;reg.value=77;captureItem(&retail,reg,{});retail.writeRegister(reg.reg,reg.value);
    GsQueueItem capture;capture.isDisplayCapture=true;capture.display.valid=true;capture.display.tick=96;
    captureItem(&retail,capture,{});t_displayCapture=&capture.display;retail.latchHostPresentationFrame();t_displayCapture=nullptr;
    GsQueueItem control;control.control=true;captureItem(&retail,control,{});
    assert(traceDone && !recording.file && std::filesystem::exists(captureName));
    GS replay;assert(replayWork(&replay));assert(replay.markers==1 && replayFlips==1 && replay.draws==2 && replay.vram==retail.vram);
    TraceHeader h;h.records=1;h.commands=1;
    std::array<uint32_t,5> shortPacket{1,12,1,2,0xffffffff};assert(!traceCommands(&replay,{(uint8_t*)shortPacket.data(),sizeof shortPacket},h,false));
    FILE* f=fopen(captureName,"rb+");assert(f);fseek(f,-1,SEEK_END);int byte=fgetc(f);fseek(f,-1,SEEK_END);fputc(byte^1,f);fclose(f);
    assert(!replayWork(&replay) && replay.draws==2);
    puts("PASS production fixture serialization, grouped packet order, initial/final VRAM, register and display replay, integrity and length rejection");
}
