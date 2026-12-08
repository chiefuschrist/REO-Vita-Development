enum Route {Software,SmallSoftware,Reference,Gpu,Elided,ColorFill,MaskedFill,DepthFill,DualFill,
            TestedBlocks,OrderedSolid,LiveTexture,SmallSolid,RouteCount};
const char* const routeNames[]={"soft","smallSoft","ref","gpuRoute","rejectAll","colorFill","maskedFill","zFill","dualFill","testBlocks","orderedSolid","liveTex","smallSolid"};
struct DrawTotals {std::atomic<unsigned long long> calls{},pixels{},us{};};
DrawTotals paths[RouteCount],gpuExecution;
std::atomic<unsigned long long> readUs{},commitOnlyUs{};
struct StateBin {
    std::atomic<bool> ready{};
    uint32_t test{},zbufFmt{},frameMask{},z{},bits{},width{},height{};
    uint64_t alpha{};
    DrawTotals work;
};
constexpr unsigned binsPerSize=16;
StateBin bins[2*binsPerSize];
DrawTotals overflow[2],previousGate[2][4];
void account(DrawTotals& dst,unsigned pixels,unsigned long long us){
    dst.pixels+=pixels;dst.us+=us;++dst.calls;
}
struct SpriteMeasurement {
    Route path;
    unsigned pixels;
    unsigned long long begin;
    DrawTotals* hist=nullptr;
    DrawTotals* gate=nullptr;
    SpriteMeasurement(unsigned w,unsigned h,const GSContext& c,const GSPrimReg& prim,bool pabe,uint32_t z):
        path(w*h<1024?SmallSoftware:Software),pixels(w*h),begin(sceKernelGetProcessTimeWide()){
        if(!xbIsGsWorker())return;
        unsigned small=pixels<1024;
        if(needsPixelDepthOrDate(c)){
            unsigned test=(c.test>>17)&3;
            unsigned reason=!(c.test&(1u<<16))||(test==1&&(c.zbuf&(1ull<<32)))?0:test==0?1:test==1?2:3;
            gate=&previousGate[bool(c.test&(1u<<14))][reason];
        }
        unsigned fmt=((c.zbuf>>24)&15)|((c.zbuf>>28)&16);
        unsigned bits=c.frame.psm|(unsigned(c.tex0.psm)<<6)|(unsigned(prim.tme)<<12)|
          (unsigned(prim.abe)<<13)|(unsigned(prim.fst)<<14)|(unsigned(c.fba&1)<<15)|
          (unsigned(pabe)<<16)|(unsigned(c.tex0.tfx)<<17)|(unsigned(tex1UsesLinearFilter(c.tex1))<<19);
        hist=&overflow[small];
        for(unsigned i=small*binsPerSize;i<(small+1)*binsPerSize;++i){
            auto& b=bins[i];
            if(!b.ready.load(std::memory_order_relaxed)){
                b.test=c.test;b.zbufFmt=fmt;b.frameMask=c.frame.fbmsk;b.bits=bits;b.width=w;b.height=h;b.alpha=c.alpha;b.z=z;
                b.ready.store(true,std::memory_order_release);
            }
            if(b.test==uint32_t(c.test)&&b.zbufFmt==fmt&&b.frameMask==c.frame.fbmsk&&b.bits==bits&&b.alpha==c.alpha){
                hist=&b.work;break;
            }
        }
    }
    ~SpriteMeasurement(){
        auto elapsed=sceKernelGetProcessTimeWide()-begin;
        account(paths[path],pixels,elapsed);
        if(gate)account(*gate,pixels,elapsed);
        if(hist)account(*hist,pixels,elapsed);
    }
};
void reportSpritePaths(){
    char line[384];
    for(unsigned base=0;base<RouteCount;base+=4){
        int n=snprintf(line,sizeof line,"sprite09 draws/pixels/us");
        for(unsigned i=base;i<std::min(unsigned(RouteCount),base+4);++i)
            n+=snprintf(line+n,sizeof(line)-n," %s=%llu/%llu/%llu",routeNames[i],paths[i].calls.load(),paths[i].pixels.load(),paths[i].us.load());
        reoRetailMark(line);
    }
    snprintf(line,sizeof line,"sprite09 gpuCompleted=%llu pixels=%llu sceneThroughCommitUs=%llu mappedReadUs=%llu vramWriteUs=%llu",
         gpuExecution.calls.load(),gpuExecution.pixels.load(),gpuExecution.us.load(),readUs.load(),commitOnlyUs.load());
    reoRetailMark(line);
    for(unsigned date=0;date<2;++date){
        int n=snprintf(line,sizeof line,"sprite09 oldGate DATE=%u draws/pixels",date);
        const char* reason[]={"dateOnly","zNever","zAlwaysWrite","zCompare"};
        for(unsigned i=0;i<4;++i)n+=snprintf(line+n,sizeof(line)-n," %s=%llu/%llu",reason[i],
            previousGate[date][i].calls.load(),previousGate[date][i].pixels.load());
        reoRetailMark(line);
    }
    for(unsigned group=0;group<2;++group){
        unsigned idx[binsPerSize],used=0;
        unsigned long long areas[binsPerSize]{};
        for(unsigned i=0;i<binsPerSize;++i){
            auto& b=bins[group*binsPerSize+i];if(!b.ready.load(std::memory_order_acquire))continue;
            areas[i]=b.work.pixels.load();idx[used++]=i;
        }
        std::sort(idx,idx+used,[&](unsigned a,unsigned b){return areas[a]>areas[b];});
        for(unsigned j=0;j<std::min(used,group?2u:4u);++j){
            auto& b=bins[group*binsPerSize+idx[j]];
            snprintf(line,sizeof line,"spriteState %s test=%05x zfmt/msk=%u/%u mask=%08x flags=%05x alpha=%llx firstWHZ=%ux%u/%08x draws=%llu pixels=%llu us=%llu",
                group?"small":"large",b.test,b.zbufFmt&15,b.zbufFmt>>4,b.frameMask,b.bits,(unsigned long long)b.alpha,b.width,b.height,b.z,b.work.calls.load(),areas[idx[j]],b.work.us.load());
            reoRetailMark(line);
        }
    }
    snprintf(line,sizeof line,"spriteState overflow large/small draws=%llu/%llu pixels=%llu/%llu",overflow[0].calls.load(),overflow[1].calls.load(),overflow[0].pixels.load(),overflow[1].pixels.load());reoRetailMark(line);
}
