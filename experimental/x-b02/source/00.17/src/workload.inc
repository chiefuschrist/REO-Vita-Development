// Private same-build GS fixture. File I/O is confined to the GS owner. An
// unrecordable control ends the fixture before it executes. No guest runs in replay.
constexpr char captureName[]="ux0:data/REOXRT001/scenario-00.17.gs";
constexpr char partialName[]="ux0:data/REOXRT001/scenario-00.17.partial";
constexpr unsigned traceLimit=3*1024*1024, recordLimit=4096;
struct TraceHeader {
    char magic[8]={'X','B','1','6','G','S','2',0};
    uint32_t stateBytes=0,payload=0,records=0,commands=0,geometry=0,markers=0,endHash=0,fileHash=0;
};
struct TraceRecord {uint32_t kind=0,size=0;};
struct TraceReg {uint64_t value;uint32_t addr,pad;};
struct TraceDisplay {uint64_t pmode,smode2,fb1,fb2,d1,d2,bg,tick;};
struct TraceContext {
    FILE* file=nullptr;TraceHeader header{};bool reading=false,valid=true;
    uint32_t hash=2166136261u;
    void bytes(void* p,size_t n){
        if(!n || !valid)return;
        valid=(reading?fread(p,1,n,file):fwrite(p,1,n,file))==n;
        if(valid)for(auto* b=static_cast<uint8_t*>(p);n--;){hash^=*b++;hash*=16777619u;}
    }
    template<class T>void field(T& value){static_assert(std::is_trivially_copyable_v<T>);bytes(&value,sizeof value);}
};
thread_local TraceContext* snapshotIO=nullptr;
thread_local bool replayingGs=false;
TraceContext recording;bool traceDone=false;
uint64_t firstKicks=0;
uint32_t endVramHash=0;
thread_local bool requestEndHash=false;
void visitSnapshot(GS* gs,TraceContext& io){
    snapshotIO=&io;gs->latchHostPresentationFrame();snapshotIO=nullptr;
}
void completeCapture(GS* gs){
    auto& io=recording;if(!io.file)return;
    requestEndHash=true;gs->latchHostPresentationFrame();requestEndHash=false;
    io.header.geometry=uint32_t(xbKickCount()-firstKicks);
    io.header.endHash=endVramHash;io.header.fileHash=io.hash;
    bool ok=io.valid && io.header.geometry && io.header.records && fseek(io.file,0,SEEK_SET)==0 &&
        fwrite(&io.header,1,sizeof(io.header),io.file)==sizeof(io.header);
    ok=(fclose(io.file)==0) && ok;io.file=nullptr;traceDone=true;
    ok=ok && rename(partialName,captureName)==0;
    char msg[225];snprintf(msg,sizeof msg,"XB16 capture %s records=%u commands=%u geometry=%u displayMarkers=%u bytes=%u finalVRAM=%08x",
        ok?"complete":"incomplete",io.header.records,io.header.commands,io.header.geometry,io.header.markers,io.header.payload,endVramHash);reoRetailMark(msg);
}
void captureItem(GS* gs,const GsQueueItem& item,const PacketFollowers& followers){
    static const bool enabled=xbFlag("capture-gs") && xbResidentMode() && !xbFlag("replay-gs");
    if(!enabled || traceDone || !xbScenarioActive())return;
    auto& io=recording;
    if(!io.file){
        static uint64_t startKicks=xbKickCount();
        if(!item.isPacket || item.control || xbKickCount()-startKicks<64)return;
        if(FILE* prior=fopen(captureName,"rb")){fclose(prior);traceDone=true;reoRetailMark("XB16 capture retained existing scenario file");return;}
        io.file=fopen(partialName,"wb");if(!io.file){traceDone=true;reoRetailMark("XB16 capture cannot open local partial file");return;}
        io.valid=fwrite(&io.header,1,sizeof(io.header),io.file)==sizeof(io.header);
        visitSnapshot(gs,io);
        long offset=ftell(io.file);if(offset<=long(sizeof(TraceHeader)))io.valid=false;
        else io.header.stateBytes=uint32_t(offset-sizeof(TraceHeader));
        firstKicks=xbKickCount();reoRetailMark("XB16 capture started with materialized scenario GS state");
    }
    unsigned len=sizeof(TraceReg),kind=2;
    if(item.isDisplayCapture){kind=3;len=sizeof(TraceDisplay);}
    else if(item.isPacket){kind=1;len=8+item.data.size()+4;
        for(unsigned i=0;i<followers.count;++i)len+=4+followers.items[i].data.size();}
    if(!io.valid || item.control || (item.isDisplayCapture && !item.display.valid) ||
       uint64_t(io.header.payload)+len+8>traceLimit || io.header.records>=recordLimit ||
       (io.header.markers>=3 && xbKickCount()-firstKicks>=256)){
        completeCapture(gs);return;
    }
    TraceRecord rec{kind,len};io.field(rec);++io.header.records;io.header.payload+=len+sizeof rec;
    if(kind==1){uint32_t count=1+followers.count,path=item.path;io.field(count);io.field(path);
        auto packet=[&](const GsQueueItem& v){uint32_t n=v.data.size();io.field(n);io.bytes(const_cast<uint8_t*>(v.data.data()),n);};
        packet(item);for(unsigned i=0;i<followers.count;++i)packet(followers.items[i]);io.header.commands+=count;
    }else if(kind==2){TraceReg r{item.value,item.reg,0};io.field(r);++io.header.commands;}
    else{auto& d=item.display;TraceDisplay v{d.pmode,d.smode2,d.dispfb1,d.dispfb2,d.display1,d.display2,d.bgcolor,d.tick};io.field(v);++io.header.markers;}
}
struct TraceCursor {
    const uint8_t* data;size_t left;
    bool take(void* out,size_t n){if(n>left)return false;if(out)memcpy(out,data,n);data+=n;left-=n;return true;}
    template<class T> bool field(T& v){return take(&v,sizeof v);}
};
uint64_t replayScanUs=0;unsigned replayFlips=0;
bool traceCommands(GS* gs,TraceCursor all,const TraceHeader& h,bool execute){
    unsigned records=0,commands=0,markers=0;
    while(all.left){
        TraceRecord r;if(!all.field(r) || r.size>all.left || ++records>recordLimit)return false;
        TraceCursor body{all.data,r.size};all.take(nullptr,r.size);
        if(r.kind==1){
            uint32_t count,path;if(!body.field(count)||!body.field(path)||!count||count>8||path>3)return false;
            PacketFollowers followers;const uint8_t* first=nullptr;uint32_t firstSize=0;
            for(unsigned i=0;i<count;++i){
                uint32_t n;if(!body.field(n)||n<16||n>body.left)return false;
                if(!i){first=body.data;firstSize=n;}
                else if(execute)followers.items[followers.count++].data.assign(body.data,body.data+n);
                body.take(nullptr,n);
            }
            commands+=count;
            if(execute){t_followers=followers.count?&followers:nullptr;gs->processGIFPacket(first,firstSize);t_followers=nullptr;}
        }else if(r.kind==2){TraceReg reg;if(!body.field(reg)||reg.addr>127)return false;
            if(execute)gs->writeRegister(reg.addr,reg.value);++commands;
        }else if(r.kind==3){TraceDisplay v;if(!body.field(v))return false;++markers;
            if(execute){GsDisplayCapture cap{};cap.valid=true;cap.tick=v.tick;cap.pmode=v.pmode;cap.smode2=v.smode2;
                cap.dispfb1=v.fb1;cap.dispfb2=v.fb2;cap.display1=v.d1;cap.display2=v.d2;cap.bgcolor=v.bg;
                t_displayCapture=&cap;capturedScan=0;gs->latchHostPresentationFrame();t_displayCapture=nullptr;
                const auto scanStart=sceKernelGetProcessTimeWide();
                if(capturedScan){if(xbFlipScan(capturedScan))++replayFlips;}
                else{
                    std::vector<uint8_t> pixels;uint32_t width=0,height=0;
                    if(gs->copyLatchedHostPresentationFrame(pixels,width,height) && width && height &&
                       uint64_t(width)*height*4==pixels.size() && ::xbPresent(reinterpret_cast<const uint32_t*>(pixels.data()),width,height)){
                        xbSoftwareScan();++replayFlips;
                    }
                }
                replayScanUs+=sceKernelGetProcessTimeWide()-scanStart;}
        }else return false;
        if(body.left)return false;
    }
    return records==h.records && commands==h.commands && markers==h.markers;
}
bool replayWork(GS* gs){
    TraceContext io;io.reading=true;
    const char* source=captureName;io.file=fopen(source,"rb");
    if(!io.file){source="ux0:data/REOXRT001/scenario-00.16.gs";io.file=fopen(source,"rb");}
    if(!io.file){reoRetailMark("XB16 replay missing private scenario-00.17.gs");return false;}
    std::unique_ptr<FILE,decltype(&fclose)> file(io.file,fclose);
    TraceHeader h;
    if(fread(&h,1,sizeof h,io.file)!=sizeof h || memcmp(h.magic,io.header.magic,8) || !h.geometry ||
       !h.payload || h.payload>traceLimit || !h.records || h.records>recordLimit ||
       h.stateBytes<(4u<<20) || h.stateBytes>(5u<<20)+8192)return false;
    // Check integrity before restoring any device-visible state.
    std::array<uint8_t,4096> scratch{};
    for(unsigned rem=h.stateBytes+h.payload;rem;){unsigned n=std::min<unsigned>(rem,scratch.size());io.bytes(scratch.data(),n);rem-=n;}
    if(!io.valid || io.hash!=h.fileHash || fgetc(io.file)!=EOF || fseek(io.file,sizeof h+h.stateBytes,SEEK_SET)!=0)return false;
    std::vector<uint8_t> payload(h.payload);
    if(fread(payload.data(),1,h.payload,io.file)!=h.payload || !traceCommands(gs,{payload.data(),payload.size()},h,false) ||
        fseek(io.file,sizeof h,SEEK_SET)!=0)return false;
    char identity[180];snprintf(identity,sizeof identity,"XB17 private workload path=%s fileHash=%08x startStateBytes=%u streamBytes=%u geometry=%u",source,h.fileHash,h.stateBytes,h.payload,h.geometry);reoRetailMark(identity);
    visitSnapshot(gs,io);if(!io.valid || ftell(io.file)!=long(sizeof h+h.stateBytes))return false;
    const auto before=xbKickCount(),start=sceKernelGetProcessTimeWide();
    replayScanUs=0;replayFlips=0;replayingGs=true;
    bool ok=traceCommands(gs,{payload.data(),payload.size()},h,true);
    xbResidentFlush(XbBoundary::Reset);replayingGs=false;
    auto elapsed=sceKernelGetProcessTimeWide()-start;
    requestEndHash=true;gs->latchHostPresentationFrame();requestEndHash=false;
    char line[260];snprintf(line,sizeof line,"XB16 replay completed=%d records=%u packetsAndRegs=%u markers=%u geometry=%llu expected=%u commandAndRetireUs=%llu finalVRAM=%08x captureVRAM=%08x exact=%d",
        ok,h.records,h.commands,h.markers,xbKickCount()-before,h.geometry,elapsed,endVramHash,h.endHash,endVramHash==h.endHash);
    reoRetailMark(line);
    snprintf(line,sizeof line,"XB16 replay physical submissions=%u presentationUs=%llu included in commandAndRetireUs",replayFlips,replayScanUs);
    reoRetailMark(line);xbRasterTransportReport();return ok && xbKickCount()-before==h.geometry;
}
