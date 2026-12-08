// Owner is the GS worker. Hardware consumes immutable mapped streams and image slots
// until finish. Guest RAM changes only after the entire detached resolve validates.
struct ResidentCommand {
    GSContext ctx{};
    GSPrimReg prim{};
    GSTexaReg texa{};
    GSTexClutReg clut{};
    GS* owner=nullptr;
    void (*replay)(const XbHwDraw&)=nullptr;
    bool pabe=false, textured=false;
    XbTextureView texture{};
    XbRect rect{};
    unsigned first=0,count=0;
};
struct ResidentSeries {
    ResidentCommand commands[residentBatches];
    XbTri triangles[residentTriangles];
    XbDrawState states[residentTriangles];
    XbTargetPages pages;
    XbPageSet sources;
    HwLiveScene live;
    uint8_t* ram=nullptr;
    unsigned size=0,count=0,used=0,emitted=0;
    XbRect extent{};
    bool broken=false;
    XbHwDraw draw(unsigned i,bool common=false) const {
        const auto& b=commands[i];
        auto rect=common?live.window:b.rect;
        return {ram,size,b.ctx,b.prim,b.pabe,triangles+b.first,b.count,rect.x,rect.y,rect.r-rect.x,rect.b-rect.y,
            b.textured?&b.texture:nullptr,states+b.first,b.owner,b.texa,b.clut,b.replay};
    }
};
ResidentSeries series;
#include "target_store.inc"
bool residentDisabled=false;
bool overlapsTarget(unsigned off,unsigned bytes){
    return (store.active && (store.pages.color.overlaps(off,bytes)||store.pages.depth.overlaps(off,bytes))) ||
        (series.count && (series.pages.color.overlaps(off,bytes)||series.pages.depth.overlaps(off,bytes)));
}
bool hasWriteHazard(unsigned off,unsigned bytes){
    return overlapsTarget(off,bytes) || (series.count && series.sources.overlaps(off,bytes));
}
unsigned imageBanks=1;
std::atomic<uint64_t> reuseAge[4]{};
bool residentStorage(){
    static const bool ready=[]{
        unsigned geometry=residentTriangles*3*(sizeof(TfxVertex)+sizeof(uint16_t));
        int rc=AllocateMappedBlock("XB15 scene geometry",SCE_KERNEL_MEMBLOCK_TYPE_USER_CDRAM_RW,geometry,
                                  SCE_GXM_MEMORY_ATTRIB_READ,&residentStreams);
        if(rc<0)return Fail("resident geometry",rc);
        for(unsigned mib=xbCacheMiB();mib>=2;mib/=2){
            rc=AllocateMappedBlock("XB16 mapped images",SCE_KERNEL_MEMBLOCK_TYPE_USER_CDRAM_RW,mib*1024*1024,
                                   SCE_GXM_MEMORY_ATTRIB_RW,&residentImages);
            if(rc>=0){imageBanks=mib/2;return true;}
        }
        return Fail("resident texture slots",rc);
    }();
    return ready;
}
struct ResidentImage {
    unsigned offset,size;
    uint64_t revision=0,age=0;
    bool pinned=false;unsigned checkedWidth=0,checkedHeight=0,checkedAddress=0;
};
std::array<ResidentImage,72> images=[]{
    std::array<ResidentImage,72> slots{};
    constexpr unsigned sizes[]={64,64,64,64,128,128,256,256,1024};
    unsigned offset=0;
    for(unsigned i=0;i<slots.size();++i){slots[i].offset=offset;slots[i].size=sizes[i%9];offset+=slots[i].size;}
    return slots;
}();
uint64_t imageClock=0;
std::atomic<uint64_t> sameContent{},contentChecks{};
int imageSlot(const XbTextureView& t){
    const unsigned bytes=std::max(8u,t.width>>t.half)*(t.height>>t.half)*4u;
    if(xbGpuFirst() && t.pixels && t.width>=8 && !t.half){
        for(unsigned i=0;i<imageBanks*9;++i)if(images[i].revision==t.revision && t.revision)return int(i);
        for(unsigned i=0;i<imageBanks*9;++i){
            auto& e=images[i];
            if(!e.revision || e.checkedWidth!=t.width || e.checkedHeight!=t.height || e.checkedAddress!=t.rawStart)continue;
            auto* prior=reinterpret_cast<const uint32_t*>(static_cast<const char*>(residentImages.base)+e.offset*1024);
            unsigned last=t.width*t.height-1;
            if(prior[0]!=t.pixels[0] || prior[last]!=t.pixels[last] || prior[last/2]!=t.pixels[last/2])continue;
            ++contentChecks;
            if(!memcmp(prior,t.pixels,bytes)){e.revision=t.revision;++sameContent;return int(i);}
        }
    }
    int best=-1;
    for(unsigned i=0;i<imageBanks*9;++i){
        auto& e=images[i];
        if(e.revision && e.revision==t.revision)return int(i);
        if(e.size*1024<bytes || e.pinned)continue;
        if(best<0){best=i;continue;}
        const auto& incumbent=images[best];
        if(bool(e.revision)!=bool(incumbent.revision)){if(!e.revision)best=i;continue;}
        if(e.size<incumbent.size || (e.size==incumbent.size && e.age<incumbent.age))best=i;
    }
    return best;
}
XbTextureView pinTexture(XbTextureView view,int slot){
    auto& e=images[slot];
    auto* storage=reinterpret_cast<uint32_t*>(static_cast<char*>(residentImages.base)+e.offset*1024);
    if(e.revision!=view.revision || !e.revision){
        if(e.revision)++residentEvicts;
        const unsigned bytes=std::max(8u,view.width>>view.half)*(view.height>>view.half)*4u;
        if(view.half){
            for(unsigned y=0;y<view.height/2;++y)for(unsigned x=0;x<view.width/2;++x)
                storage[y*(view.width/2)+x]=view.pixels[(y*2)*view.width+x*2];
        }else if(view.width<8){
            for(unsigned y=0;y<view.height;++y)memcpy(storage+8*y,view.pixels+y*view.width,4*view.width);
        }else memcpy(storage,view.pixels,bytes);
        ++residentUploads;residentUploadBytes+=bytes;e.revision=view.revision;
        e.checkedWidth=view.half?0:view.width;e.checkedHeight=view.height;e.checkedAddress=view.rawStart;
    }else{++residentHits;auto age=imageClock-e.age;++reuseAge[age<4?0:age<16?1:age<64?2:3];}
    e.age=++imageClock;e.pinned=true;view.pixels=storage;return view;
}
XbDirtyTiles unionTiles(){
    XbDirtyTiles all;
    for(unsigned i=0;i<series.count;++i){
        XbDirtyTiles part(series.draw(i,true));
        for(unsigned row=0;row<16;++row)all.rows[row]|=part.rows[row];
    }
    return all;
}
bool insideImported(const XbHwDraw& d){
    if(!series.live.window.contains(XbRect::from(d)))return false;
    auto common=d;auto w=series.live.window;
    common.x=w.x;common.y=w.y;common.w=w.r-w.x;common.h=w.b-w.y;
    XbDirtyTiles part(common);
    for(unsigned i=0;i<16;++i)if(part.rows[i]&~series.live.tiles.rows[i])return false;
    return true;
}
void emitSeries(){
    if(!series.count || series.broken)return;
    if(!series.live.begun){
        series.live.window=store.active?store.window:series.extent;
        series.live.tiles=store.active?storeTiles(store.image()):unionTiles();
        if(store.saved){
            refreshStore();
            if(!swapStore()){series.broken=true;return;}
            series.live.continuation=true;
        }
        // A later batch may draw anywhere already imported. Protect even idle pages
        // in the common window from intervening host writes.
        if(!series.pages.add(series.draw(0,true))){series.broken=true;return;}
    }
    while(series.emitted<series.count){
        auto draw=series.draw(series.emitted,true);
        series.live.first=series.commands[series.emitted].first;
        if(!drawHardware(draw,false,&series.live)){series.broken=true;return;}
        ++series.emitted;
    }
}
bool finishSeries(XbBoundary reason,bool keep=false){
    if(!series.count){if(!keep)releaseStore();return true;}
    ++residentCauses[unsigned(reason)];
    emitSeries();
    if(series.live.begun){
        auto start=sceKernelGetProcessTimeWide();
        int end=sceGxmEndScene(context,nullptr,nullptr);
        sceGxmFinish(context);
        residentWait+=sceKernelGetProcessTimeWide()-start;
        if(end<0){Fail("resident end",end);series.broken=true;}
    }
    if(store.active && !series.broken){
        auto touched=unionTiles();
        for(unsigned i=0;i<16;++i){
            store.dirty.rows[i]|=touched.rows[i];
            if(xbWritesZ(store.ctx))store.depthDirty.rows[i]|=touched.rows[i];
        }
        if(!store.saved)++storeLoads;
        store.saved=true;++storeSerial;++storeKeeps;
        residentRendered+=series.used;
        for(unsigned i=0;i<series.count;++i){
            const auto& c=series.commands[i];hwPrims[unsigned(c.prim.type)]+=c.count;
            if(c.prim.type==GS_PRIM_SPRITE)++residentSprites;
            else{++residentRealBatches;residentRealTriangles+=c.count;}
        }
    }else if(!series.broken){
        auto start=sceKernelGetProcessTimeWide();
        const auto d=series.draw(0,true);
        unsigned covered=0;unsigned pixels=0;
        series.live.tiles.spans(d,[&](int,int a,int b){pixels+=b-a;});
        if(!hwResolve(d,series.live.tiles,static_cast<const uint32_t*>(output.base),
                      static_cast<const float*>(hwDepth.base),static_cast<const uint8_t*>(hwStencil.base),xbWidth,covered))
            series.broken=true;
        else{
            ++residentReads;
            const unsigned cb=d.ctx.frame.fbmsk==~0u?0:(xbIs16(d.ctx.frame.psm)?2:4);
            const unsigned zfmt=(d.ctx.zbuf>>24)&15;
            const unsigned zb=xbWritesZ(d.ctx)?(xbIs16(zfmt)?2:zfmt==1?3:4):0;
            // Two stencil traversals; color and depth values consumed for covered pixels only.
            residentReadBytes+=uint64_t(pixels)*2+uint64_t(covered)*((cb?4:0)+(zb?8:0));
            residentWriteBytes+=uint64_t(covered)*(cb+zb);
            residentRendered+=series.used;
            for(unsigned i=0;i<series.count;++i){
                const auto& cmd=series.commands[i];
                if(cmd.prim.type==GS_PRIM_SPRITE)++residentSprites;
                else{++residentRealBatches;residentRealTriangles+=cmd.count;}
            }
            for(unsigned i=0;i<series.count;++i)hwPrims[unsigned(series.commands[i].prim.type)]+=series.commands[i].count;
            hwMarked+=covered;hwTested+=pixels;
        }
        residentResolve+=sceKernelGetProcessTimeWide()-start;
    }
    const bool ok=!series.broken;
    if(!ok){
        residentDisabled=true;
        if(store.saved){
            store={};series.count=series.used=series.emitted=0;series.live={};storeQuarantined=true;
            throw std::runtime_error("XB16 store device failed after retained checkpoint; stopped before ambiguous replay");
        }
        store={};
        reoRetailMark("XB15 detached scene failed before guest commit; ordered software replay and device quarantine");
        for(unsigned i=0;i<series.count;++i){
            auto d=series.draw(i);
            if(d.replay)d.replay(d);
            else if(d.owner)throw std::runtime_error("resident draw missing replay");
        }
        ++residentReplays;
    }
    series.count=series.used=series.emitted=0;
    series.pages={};series.sources={};series.live={};series.broken=false;
    for(auto& e:images)e.pinned=false;
    if(!keep)releaseStore();
    return ok;
}
std::atomic<uint64_t> switchTo[4]{},sharedZSwitches{},stateOnlySwitches{};
bool offerResident(const XbHwDraw& d){
    if(residentDisabled || !d.states || !d.replay || !d.count || d.count>residentTriangles ||
       (d.texture && ((!xbGpuFirst() && d.texture->width<8) || !d.texture->revision)) || !residentStorage())return false;
    XbTargetPages single;
    if(!single.add(d))return false;
    auto rect=XbRect::from(d);
    XbRect box;XbTargetPages full;
    const bool eligible=storeShape(d,box,full) && prepareAlternate();
    if(store.active && (!eligible || store.ram!=d.ram || !xbSameTargets(store.ctx,d.ctx))){
        unsigned next=d.ctx.frame.fbp;++switchTo[next==0?0:next==112?1:next==337?2:3];
        if(store.ctx.frame.fbp!=next && store.ctx.zbuf==d.ctx.zbuf)++sharedZSwitches;
        if(store.ctx.frame.fbp==next)++stateOnlySwitches;
        finishSeries(XbBoundary::Target);
    }
    if(eligible && !store.active){
        if(series.count)finishSeries(XbBoundary::Target);
        if(residentDisabled)return false;
        store.active=true;store.ram=d.ram;store.bytes=d.size;store.ctx=d.ctx;store.prim=d.prim;
        store.window=box;store.pages=full;
    }
    if(series.count){
        auto extent=series.extent.merged(rect);
        auto pages=series.pages;
        auto bounds=d;bounds.x=extent.x;bounds.y=extent.y;bounds.w=extent.r-extent.x;bounds.h=extent.b-extent.y;
        XbTargetPages boundingPages;
        if(series.ram!=d.ram || !xbSameTargets(series.commands[0].ctx,d.ctx) || !pages.add(d) || !boundingPages.add(bounds) ||
           extent.r-extent.x>xbWidth || extent.b-extent.y>xbHeight)
            finishSeries(XbBoundary::Target);
        else if(series.count==residentBatches || series.used+d.count>residentTriangles)
            finishSeries(XbBoundary::Capacity,store.active);
        else if(series.live.begun && !insideImported(d))finishSeries(XbBoundary::Window);
    }
    int slot=-1;
    if(d.texture && (slot=imageSlot(*d.texture))<0){
        ++residentPinned;finishSeries(XbBoundary::Arena,store.active);slot=imageSlot(*d.texture);
        if(slot<0)return false;
    }
    if(residentDisabled)return false;
    if(!series.count){series.ram=d.ram;series.size=d.size;series.extent=rect;}
    else series.extent=series.extent.merged(rect);
    series.pages.add(d);
    auto& c=series.commands[series.count++];
    c.ctx=d.ctx;c.prim=d.prim;c.texa=d.texa;c.clut=d.clut;c.owner=d.owner;c.replay=d.replay;
    c.pabe=d.pabe;c.textured=d.texture!=nullptr;c.rect=rect;c.count=d.count;c.first=series.used;
    if(d.texture){
        c.texture=pinTexture(*d.texture,slot);
        auto remember=[&](unsigned off,unsigned bytes){
            if(bytes)for(unsigned page=off/8192;page<512 && page<=(uint64_t(off)+bytes-1)/8192;++page)series.sources.bits.set(page);
        };
        remember(c.texture.rawStart,c.texture.rawBytes);remember(c.texture.paletteStart,c.texture.paletteBytes);
    }
    std::copy_n(d.triangles,d.count,series.triangles+series.used);
    std::copy_n(d.states,d.count,series.states+series.used);
    series.used+=d.count;++residentOffers;
    // Gather the first tiles before opening an SGX scene. Once open, more draws
    // within those tiles append immediately, including after the queue becomes empty.
    if(series.live.begun || series.used>=384 || series.count>=16){
        emitSeries();
        if(series.broken)finishSeries(XbBoundary::Event);
    }
    return true;
}
