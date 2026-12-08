void readStoreRegion(unsigned off,unsigned bytes,XbBoundary why){
    if(!overlapsTarget(off,bytes))return;
    if(!store.active){finishSeries(why);return;}
    finishSeries(why,true);if(!store.saved)return;
    const uint64_t end=uint64_t(off)+bytes;
    auto resolve=[&](bool depth){
        const auto& c=store.ctx;
        if(depth && !xbWritesZ(c))return;
        auto mask=depth?store.depthDirty:store.dirty;
        for(int row=0;row<16;++row){
            auto bits=mask.rows[row];
            while(bits){
                unsigned x=__builtin_ctz(bits);bits&=bits-1;
                const auto& w=store.window;
                unsigned ax=w.x+32*x,ay=w.y+32*row;
                unsigned rx=std::min<unsigned>(ax+32,w.r)-1,by=std::min<unsigned>(ay+32,w.b)-1;
                unsigned base=depth?c.zbuf&511:c.frame.fbp;
                unsigned ph=depth && xbIs16((c.zbuf>>24)&15)?64:32;
                uint64_t first=(base+ay/ph*c.frame.fbw+ax/64)*8192ull,last=(base+by/ph*c.frame.fbw+rx/64+1)*8192ull;
                if(last<=off || end<=first)mask.rows[row]&=~(1u<<x);
            }
        }
        materializePlane(mask,!depth,depth);
    };
    resolve(false);resolve(true);
}

// Caller supplies the conservative pixel bounds already used by the rasterizer.
std::atomic<uint64_t> cpuEvents[6]{},cpuClasses[8]{},cpuReasons[8]{},cpuArea{};
struct CpuBin {uint64_t key=0,count=0,area=0;};
CpuBin cpuBins[12];
std::mutex cpuBinLock;
void cpuBoundary(const GSContext& c,const GSPrimReg& p,int x,int y,int r,int b,unsigned site,unsigned reason,const GSTexClutReg& clut={}){
    if(!store.active && !series.count)return;
    XbRect rect{x,y,r,b};
    uint64_t area=r>x && b>y?uint64_t(r-x)*(b-y):0;
    const unsigned cls=unsigned(p.type)&7;
    const uint64_t key=uint64_t(c.frame.fbp)|(uint64_t(c.zbuf&511)<<9)|(uint64_t(c.tex0.psm)<<18)|
        (uint64_t(c.test&0x7ffff)<<24)|(uint64_t(p.tme)<<43)|(uint64_t(p.abe)<<44)|
        (uint64_t(cls)<<45)|(uint64_t(site)<<48)|(uint64_t(reason)<<52);
    ++cpuEvents[site];++cpuClasses[cls];++cpuReasons[reason];cpuArea+=area;
    {std::lock_guard<std::mutex> lock(cpuBinLock);
        CpuBin* least=&cpuBins[0];
        for(auto& bin:cpuBins){if(bin.count && bin.key==key){least=&bin;break;}if(bin.count<least->count)least=&bin;}
        if(!least->count || least->key==key){least->key=key;++least->count;least->area+=area;}
        else for(auto& bin:cpuBins)if(bin.count)--bin.count;
    }
    if(!store.active){finishSeries(XbBoundary::CpuDraw);return;}
    auto full=[&]{finishSeries(XbBoundary::CpuDraw);};
    if(!area || x<0 || y<0 || r>int(c.frame.fbw)*64 || (c.frame.psm>1 && !xbIs16(c.frame.psm))){full();return;}
    if(p.tme){
        const auto& t=c.tex0;
        const bool indexed=t.psm==GS_PSM_T4 || t.psm==GS_PSM_T8;
        if((c.clamp&10) || t.tw>10 || t.th>10 || !t.tbw || (!indexed && t.psm>1 && !xbIs16(t.psm))){full();return;}
        unsigned pw=indexed?128:64,ph=t.psm==GS_PSM_T4?128:(indexed || xbIs16(t.psm))?64:32;
        unsigned pitch=indexed?std::max(1u,unsigned(t.tbw)>>1):unsigned(t.tbw);
        unsigned count=((1u<<t.th)-1)/ph*pitch+((1u<<t.tw)-1)/pw+1+bool(t.tbp0&31);
        unsigned start=(t.tbp0>>5)*8192;
        if(uint64_t(start)+count*8192ull>store.bytes){full();return;}
        readStoreRegion(start,count*8192,XbBoundary::Texture);
        if(indexed){
            if(t.cpsm>1 && !xbIs16(t.cpsm)){full();return;}
            unsigned height=xbIs16(t.cpsm)?64:32, pitch=std::max(1u,unsigned(clut.cbw));
            unsigned first=(t.cbp/32+clut.cov/height*pitch+clut.cou/64)*8192;
            unsigned end=(t.cbp/32+(clut.cov+31)/height*pitch+(clut.cou+15)/64+1+bool(t.cbp&31))*8192;
            if(end>store.bytes){full();return;}
            readStoreRegion(first,end-first,XbBoundary::Palette);
        }
    }
    XbHwDraw op{store.ram,store.bytes,c,p,false,nullptr,0,x,y,r-x,b-y,nullptr};
    XbTargetPages access;
    if(!access.add(op)){full();return;}
    auto target=store.pages.color.bits|store.pages.depth.bits;
    auto touched=access.color.bits|access.depth.bits;
    if((touched&target).none()){
        if((series.sources.bits&touched).any())finishSeries(XbBoundary::CpuDraw,true);
        ++storeCpuMiss;return;
    }
    if(c.frame.psm!=store.ctx.frame.psm || c.frame.fbp!=store.ctx.frame.fbp || c.frame.fbw!=store.ctx.frame.fbw ||
       !store.window.contains(rect) || (xbReadsZ(c) && (!xbReadsZ(store.ctx) ||
       (c.zbuf&0x0f0001ffull)!=(store.ctx.zbuf&0x0f0001ffull)))){full();return;}
    finishSeries(XbBoundary::CpuDraw,true);
    if(!store.saved)return;
    XbDirtyTiles tiles;
    unsigned first=(x-store.window.x)/32,last=(r-1-store.window.x)/32;
    unsigned bits=(~0u<<first)&(~0u>>(31-last));
    for(int row=(y-store.window.y)/32;row<=(b-1-store.window.y)/32;++row)tiles.rows[row]=bits;
    materialize(tiles);
    for(int i=0;i<16;++i)store.patch.rows[i]|=tiles.rows[i];
    ++storeSerial;
}
