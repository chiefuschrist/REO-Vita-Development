// One complete, independently owned scissor surface. Color ping-pongs, while
// DF32M/S8 is force-loaded/stored by GXM. Coordinates are local to window.
struct TargetStore {
    bool active=false, saved=false;
    GSContext ctx{}; GSPrimReg prim{};
    uint8_t* ram=nullptr;unsigned bytes=0;
    XbRect window{};XbTargetPages pages{};
    XbDirtyTiles dirty{},depthDirty{},patch{};
    XbHwDraw image()const{
        return {ram,bytes,ctx,prim,false,nullptr,0,window.x,window.y,window.r-window.x,window.b-window.y,nullptr};
    }
};
TargetStore store;
std::atomic<uint64_t> storeLoads{},storeKeeps{},storeMats{},storeMatPixels{},storePatches{},storeCpuMiss{},storeDirect{},storeDirectSame{},storePatchUs{},storeScanUs{};
bool storeQuarantined=false;
uint64_t storeSerial=0;
bool storeShape(const XbHwDraw& d,XbRect& box,XbTargetPages& pages){
    if(!xbGpuFirst() || storeQuarantined || d.ctx.frame.psm!=GS_PSM_CT32 || d.ctx.frame.fbmsk)return false;
    const auto& s=d.ctx.scissor;
    box={int(s.x0),int(s.y0),std::min({int(s.x1)+1,int(d.ctx.frame.fbw)*64,int(s.x0)+xbWidth}),
         std::min(int(s.y1)+1,int(s.y0)+xbHeight)};
    if(!box.contains(XbRect::from(d)))return false;
    auto q=d;q.x=box.x;q.y=box.y;q.w=box.r-box.x;q.h=box.b-box.y;
    if(!pages.add(q))return false;
    for(unsigned i=d.size/8192;i<512;++i)if(pages.color.bits[i]||pages.depth.bits[i])return false;
    return true;
}
XbDirtyTiles storeTiles(const XbHwDraw& d){
    XbDirtyTiles t;
    const unsigned nx=(d.w+31)/32;
    for(int y=0;y<(d.h+31)/32;++y)t.rows[y]=~0u>>(32-nx);
    return t;
}
bool anyTiles(const XbDirtyTiles& tiles){for(auto bits:tiles.rows)if(bits)return true;return false;}
void materializePlane(const XbDirtyTiles& mask,bool color,bool depth){
    if(!store.saved)return;
    XbDirtyTiles selected;
    for(int i=0;i<16;++i)selected.rows[i]=mask.rows[i]&((color?store.dirty.rows[i]:0u)|(depth?store.depthDirty.rows[i]:0u));
    if(!anyTiles(selected))return;
    auto state=store.ctx;
    if(!color)state.frame.fbmsk=~0u;
    if(!depth)state.zbuf|=1ull<<32;
    const auto& b=store.window;
    XbHwDraw d{store.ram,store.bytes,state,store.prim,false,nullptr,0,b.x,b.y,b.r-b.x,b.b-b.y,nullptr};
    unsigned covered=0;auto start=sceKernelGetProcessTimeWide();
    if(!hwResolve(d,selected,static_cast<const uint32_t*>(output.base),
                  static_cast<const float*>(hwDepth.base),static_cast<const uint8_t*>(hwStencil.base),xbWidth,covered)){
        storeQuarantined=true;store.active=false;
        throw std::runtime_error("XB16 store invalid detached tile before CPU writeback");
    }
    for(int i=0;i<16;++i){
        if(color)store.dirty.rows[i]&=~selected.rows[i];
        if(depth)store.depthDirty.rows[i]&=~selected.rows[i];
    }
    unsigned pixels=0;selected.spans(d,[&](int,int a,int b){pixels+=b-a;});
    unsigned zb=!depth || !xbWritesZ(store.ctx)?0:xbIs16((state.zbuf>>24)&15)?2:((state.zbuf>>24)&15)==1?3:4;
    residentReadBytes+=uint64_t(pixels)*2+uint64_t(covered)*((color?4:0)+(zb?8:0));
    residentWriteBytes+=uint64_t(covered)*((color?4:0)+zb);
    ++storeMats;++residentReads;storeMatPixels+=covered;residentResolve+=sceKernelGetProcessTimeWide()-start;
}
void materialize(const XbDirtyTiles& mask){
    // A CPU write marks the tile stale in both planes only after both old
    // planes have been materialized. Read-only transfers may export one plane.
    materializePlane(mask,true,true);
}
void releaseStore(){
    if(store.active){auto mask=storeTiles(store.image());materialize(mask);store={};}
}
// When a CPU rectangle updates a retained page, materialize its touched tiles
// first. Both planes reload only these tiles on the next scene or direct scanout.
void refreshStore(){
    if(!store.active || !anyTiles(store.patch))return;
    const auto start=sceKernelGetProcessTimeWide();
    const auto d=store.image();auto* col=static_cast<uint32_t*>(output.base);
    auto* dep=static_cast<float*>(hwDepth.base);auto* tags=static_cast<uint8_t*>(hwStencil.base);
    unsigned patched=0;const bool z=xbReadsZ(d.ctx);const unsigned zm=hwZMask((d.ctx.zbuf>>24)&15);
    store.patch.spans(d,[&](int y,int a,int b){
        memset(tags+y*xbWidth+a,0,b-a);
        for(int x=a;x<b;++x){
            const unsigned i=y*xbWidth+x;
            memcpy(col+i,d.ram+hwColorOffset(d,d.x+x,d.y+y),4);
            if(z){uint32_t word=0;memcpy(&word,d.ram+hwZOffset(d,d.x+x,d.y+y),zm==65535?2:4);
                word=hwDepthWithCoverage(word&zm);memcpy(dep+i,&word,4);}
        }
        patched+=b-a;
    });
    storePatches+=patched;store.patch={};storePatchUs+=sceKernelGetProcessTimeWide()-start;
}
