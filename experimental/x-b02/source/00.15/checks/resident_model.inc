// Compile the production ownership queue and swizzled materializer. The mock
// device shades one distinctive sample per draw and never writes guest memory.
#include "../src/resident_plan.h"
namespace resident_model {
struct MappedBlock{void* base=nullptr;};
struct TfxVertex{float lanes[16];};
constexpr unsigned residentBatches=64,residentTriangles=1024;
struct HwLiveScene{XbDirtyTiles tiles;XbRect window;bool begun=false;unsigned first=0;};
constexpr int SCE_KERNEL_MEMBLOCK_TYPE_USER_CDRAM_RW=0,SCE_GXM_MEMORY_ATTRIB_READ=0,context=0;
int AllocateMappedBlock(const char*,int,unsigned size,int,MappedBlock* out){
    out->base=calloc(1,size);return out->base?0:-1;
}
bool Fail(const char*,int){return false;}
unsigned ends=0,waits=0,replays=0;
int sceGxmEndScene(int,void*,void*){++ends;return 0;}
void sceGxmFinish(int){++waits;}
uint32_t colors[xbWidth*64];float depth[xbWidth*64];uint8_t tags[xbWidth*64];
MappedBlock residentStreams,residentImages,output{colors},hwDepth{depth},hwStencil{tags};
uint64_t residentWait{},residentResolve{},residentReadBytes{},residentWriteBytes{},residentReads{},
    residentOffers{},residentRendered{},residentHits{},residentUploads{},residentUploadBytes{},
    residentEvicts{},residentPinned{},residentSprites{},residentReplays{},residentRealBatches{},residentRealTriangles{};
uint64_t residentCauses[unsigned(XbBoundary::Count)]{},hwPrims[8]{},hwMarked{},hwTested{};
bool failTag=false;
uint32_t shade(const XbHwDraw& d){return d.texture?d.texture->pixels[0]:d.triangles[0][0].r;}
bool drawHardware(const XbHwDraw& d,bool,HwLiveScene* live){
    if(!live->begun){memset(tags,0,sizeof tags);live->begun=true;}
    int x=int(d.triangles[0][0].x)-d.x,y=int(d.triangles[0][0].y)-d.y;
    assert(x>=0 && y>=0 && x<d.w && y<d.h && y<64);
    const int i=y*xbWidth+x;
    colors[i]=shade(d);uint32_t z=hwDepthWithCoverage(0x800000);memcpy(depth+i,&z,4);
    tags[i]=failTag?2:1;return true;
}
#include "../src/resident_scene.inc"
void run(){
    std::vector<uint8_t> ram(4<<20,0);
    GSContext c{};c.frame={0,4,GS_PSM_CT32,0};c.zbuf=80;c.test=1<<16|2<<17;c.scissor={0,255,0,63};
    GSPrimReg p{};p.type=GS_PRIM_TRISTRIP;
    XbTri tri{};for(auto& v:tri){v.x=2;v.y=3;v.r=49;}
    XbDrawState state{};XbHwDraw d{ram.data(),unsigned(ram.size()),c,p,false,&tri,1,0,0,32,32,nullptr,&state};
    d.replay=[](const XbHwDraw& j){
        unsigned off=hwColorOffset(j,int(j.triangles[0][0].x),int(j.triangles[0][0].y));
        uint32_t val=shade(j);
        if(!replays){uint32_t old;memcpy(&old,j.ram+off,4);assert(old==49);}
        ++replays;memcpy(j.ram+off,&val,4);
    };
    auto read=[&](unsigned off){uint32_t w;memcpy(&w,ram.data()+off,4);return w;};
    uint32_t source[64]{};source[0]=391;
    XbTextureView t{source,8,8,1,true,true,190*8192,8192,211*8192,64};
    unsigned color=hwColorOffset(d,2,3),z=hwZOffset(d,2,3);
    d.texture=&t;
    assert(offerResident(d));source[0]=999;
    assert(overlapsTarget(z,4) && overlapsTarget(color,4));
    assert(!hasWriteHazard(100*8192,4) && hasWriteHazard(t.rawStart,1) && hasWriteHazard(t.paletteStart,4));
    assert(!overlapsTarget(t.rawStart,8));emitSeries();assert(series.live.begun && !read(color));
    assert(offerResident(d));assert(series.emitted==2 && ends==0);
    assert(finishSeries(XbBoundary::Texture) && read(color)==391 && read(z)==0x800000);
    assert(residentHits==1 && residentUploads==1 && waits==1 && !overlapsTarget(color,1));
    // Changing the frame retires its previous owner; command records own their GS state.
    d.texture=nullptr;assert(offerResident(d));c.frame.fbp=20;assert(offerResident(d));
    assert(ends==2 && read(color)==49 && !read(hwColorOffset(d,2,3)));
    assert(finishSeries(XbBoundary::Display) && read(hwColorOffset(d,2,3))==49);
    // A sparse target union imports interposed pages while resident.
    c.frame.fbp=0;
    assert(offerResident(d));d.x=128;for(auto& v:tri)v.x=130;
    assert(offerResident(d));emitSeries();assert(hasWriteHazard(8192,4));
    d.x=64;for(auto& v:tri)v.x=66;assert(offerResident(d));
    assert(residentCauses[unsigned(XbBoundary::Window)]==1);
    finishSeries(XbBoundary::Transfer);
    // Reject an in-place colour/depth alias and a window beyond the real framebuffer.
    c.zbuf=0;assert(!offerResident(d));c.zbuf=80;d.x=256;assert(!offerResident(d));
    d.x=0;for(auto& v:tri)v.x=2;
    // Cached immutable pixels survive slot churn and multiple simultaneous bindings.
    d.texture=&t;
    for(unsigned i=0;i<11;++i){source[0]=500+i;t.revision=10+i;assert(offerResident(d));}
    assert(residentPinned>0 && residentEvicts>0);finishSeries(XbBoundary::Arena);
    assert(read(color)==510);
    d.texture=nullptr;
    for(unsigned i=0;i<66;++i)assert(offerResident(d));
    assert(residentCauses[unsigned(XbBoundary::Capacity)]==1);finishSeries(XbBoundary::CpuDraw);
    assert(read(color)==49 && read(hwColorOffset(d,3,3))==0);
    // Bad final stencil must fail before guest commit; exactly two original operations replay.
    tri[0].r=17;assert(offerResident(d));tri[0].r=22;assert(offerResident(d));tri[0].r=33;
    failTag=true;assert(!finishSeries(XbBoundary::CpuDraw));
    assert(replays==2 && read(color)==22 && residentDisabled && !offerResident(d));
    assert(finishSeries(XbBoundary::CpuDraw) && replays==2 && ends==waits);
    puts("PASS production resident ownership: deferred color/Z, immutable input, feedback, disjoint transfers, imported pages, dirty resolve, windows, targets, pinned slots, capacity and exactly-once fallback");
}

void integration(){
    // New modeled device session. Use the real drawSprite, decodeTexture and
    // palette address calculation, with only the hardware fragments supplied by the mock.
    residentDisabled=failTag=false;
    for(auto& image:images)image={image.offset,image.size};
    std::vector<uint8_t> mem(4<<20);
    GS gs{};gs.m_vram=mem.data();gs.m_vramSize=mem.size();
    auto& c=gs.m_ctx[0];c.frame={10,1,GS_PSM_CT32,0};c.zbuf=100;c.scissor={0,31,0,31};
    gs.m_prim={};gs.m_prim.type=GS_PRIM_SPRITE;gs.m_prim.fst=true;
    auto& a=gs.m_vtxQueue[0];auto& b=gs.m_vtxQueue[1];a={};b={};
    a.q=b.q=1;b.x=b.y=32;b.u=b.v=32*16;b.r=67;b.a=128;
    routeToResident=residentTest=true;
    auto read=[&](unsigned page){uint32_t word;memcpy(&word,mem.data()+page*8192,4);return word;};
    auto tc=residentCauses[unsigned(XbBoundary::Texture)],pc=residentCauses[unsigned(XbBoundary::Palette)];
    gs.m_rasterizer.drawPrimitive(&gs);assert(series.count==1 && read(10)==0);
    c.frame.fbp=20;gs.m_prim.tme=true;
    c.tex0.tbp0=10*32;c.tex0.tbw=1;c.tex0.tw=c.tex0.th=5;c.tex0.psm=GS_PSM_CT32;
    c.tex0.tfx=c.tex0.tcc=1;
    gs.m_rasterizer.drawPrimitive(&gs);
    assert(series.count==1 && residentCauses[unsigned(XbBoundary::Texture)]==tc+1 && read(10)==67 && !read(20));
    c.frame.fbp=30;c.tex0.psm=GS_PSM_T8;c.tex0.tbp0=50*32;c.tex0.cbp=20*32;c.tex0.cpsm=GS_PSM_CT32;
    gs.m_rasterizer.drawPrimitive(&gs);
    assert(series.count==1 && residentCauses[unsigned(XbBoundary::Palette)]==pc+1 && read(20)==67 && !read(30));
    // A point routes to the CPU and must observe the completed indexed sprite.
    gs.m_prim.tme=false;gs.m_prim.type=GS_PRIM_POINT;gs.m_vtxQueue[0].x=5;gs.m_vtxQueue[0].y=5;
    gs.m_rasterizer.drawPrimitive(&gs);assert(!series.count && read(30)==67);
    residentTest=routeToResident=false;
    puts("PASS integrated target-to-texture and target-to-CLUT feedback, indexed sampling and ordered point fallback through production GS kick routing");
}
}
