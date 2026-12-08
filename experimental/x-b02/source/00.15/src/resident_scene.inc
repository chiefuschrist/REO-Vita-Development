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
bool residentDisabled=false;
bool overlapsTarget(unsigned off,unsigned bytes){
    return series.count && (series.pages.color.overlaps(off,bytes)||series.pages.depth.overlaps(off,bytes));
}
bool hasWriteHazard(unsigned off,unsigned bytes){
    return overlapsTarget(off,bytes) || (series.count && series.sources.overlaps(off,bytes));
}
bool residentStorage(){
    static const bool ready=[]{
        unsigned geometry=residentTriangles*3*(sizeof(TfxVertex)+sizeof(uint16_t));
        int rc=AllocateMappedBlock("XB15 scene geometry",SCE_KERNEL_MEMBLOCK_TYPE_USER_CDRAM_RW,geometry,
                                  SCE_GXM_MEMORY_ATTRIB_READ,&residentStreams);
        if(rc<0)return Fail("resident geometry",rc);
        rc=AllocateMappedBlock("XB15 texture slots",SCE_KERNEL_MEMBLOCK_TYPE_USER_CDRAM_RW,2*1024*1024,
                               SCE_GXM_MEMORY_ATTRIB_READ,&residentImages);
        return rc>=0 || Fail("resident texture slots",rc);
    }();
    return ready;
}
struct ResidentImage {
    unsigned offset,size;
    uint64_t revision=0,age=0;
    bool pinned=false;
};
ResidentImage images[]={{0,64},{64,64},{128,64},{192,64},{256,128},{384,128},{512,256},{768,256},{1024,1024}};
uint64_t imageClock=0;
int imageSlot(const XbTextureView& t){
    const unsigned bytes=t.width*t.height*4u;
    int best=-1;
    for(unsigned i=0;i<std::size(images);++i){
        auto& e=images[i];
        if(e.revision && e.revision==t.revision)return int(i);
        if(e.size*1024<bytes || e.pinned)continue;
        if(best<0 || e.size<images[best].size || (e.size==images[best].size && e.age<images[best].age))best=i;
    }
    return best;
}
XbTextureView pinTexture(XbTextureView view,int slot){
    auto& e=images[slot];
    auto* storage=reinterpret_cast<uint32_t*>(static_cast<char*>(residentImages.base)+e.offset*1024);
    if(e.revision!=view.revision || !e.revision){
        if(e.revision)++residentEvicts;
        const unsigned bytes=view.width*view.height*4;
        memcpy(storage,view.pixels,bytes);
        ++residentUploads;residentUploadBytes+=bytes;e.revision=view.revision;
    }else ++residentHits;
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
        series.live.window=series.extent;
        series.live.tiles=unionTiles();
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
bool finishSeries(XbBoundary reason){
    if(!series.count)return true;
    ++residentCauses[unsigned(reason)];
    emitSeries();
    if(series.live.begun){
        auto start=sceKernelGetProcessTimeWide();
        int end=sceGxmEndScene(context,nullptr,nullptr);
        sceGxmFinish(context);
        residentWait+=sceKernelGetProcessTimeWide()-start;
        if(end<0){Fail("resident end",end);series.broken=true;}
    }
    if(!series.broken){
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
    return ok;
}
bool offerResident(const XbHwDraw& d){
    if(residentDisabled || !d.states || !d.replay || !d.count || d.count>residentTriangles ||
       (d.texture && (d.texture->width<8 || !d.texture->revision)) || !residentStorage())return false;
    XbTargetPages single;
    if(!single.add(d))return false;
    auto rect=XbRect::from(d);
    if(series.count){
        auto extent=series.extent.merged(rect);
        auto pages=series.pages;
        auto bounds=d;bounds.x=extent.x;bounds.y=extent.y;bounds.w=extent.r-extent.x;bounds.h=extent.b-extent.y;
        XbTargetPages boundingPages;
        if(series.ram!=d.ram || !xbSameTargets(series.commands[0].ctx,d.ctx) || !pages.add(d) || !boundingPages.add(bounds) ||
           extent.r-extent.x>xbWidth || extent.b-extent.y>xbHeight)
            finishSeries(XbBoundary::Target);
        else if(series.count==residentBatches || series.used+d.count>residentTriangles)
            finishSeries(XbBoundary::Capacity);
        else if(series.live.begun && !insideImported(d))finishSeries(XbBoundary::Window);
    }
    int slot=-1;
    if(d.texture && (slot=imageSlot(*d.texture))<0){
        ++residentPinned;finishSeries(XbBoundary::Arena);slot=imageSlot(*d.texture);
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
