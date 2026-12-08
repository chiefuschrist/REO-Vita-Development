// Included beside writeNoBlend32 to share the software GS framebuffer operations.
namespace {
#include "sprite_ops.inc"
#include "sprite_sample.inc"
#include "sprite_metrics.inc"
enum Reject { Off, Other, Owner, Empty, Size, Surface, Depth, Date, Both, Mapping, Alias, RejectCount };
struct RasterStats {
    std::atomic<uint64_t> classes[8]{}, rejects[RejectCount]{}, rejectedPixels[RejectCount]{};
    std::atomic<uint64_t> accepted[2]{}, committedPixels{}, readbacks{}, commitUs{}, decodeUs{};
} stats;
struct Destination {
    uint8_t* vram;
    uint32_t bytes, block, stride;
    int x,y;
    GSContext ctx;
    bool abe,pabe;
    uint32_t z;
    int sx,sy,phaseX,phaseY;
    bool flipX,flipY;
};
struct SpriteBatch {
    XbSprite draws[xbBatchMax];
    Destination destinations[xbBatchMax];
    unsigned count{},height{};
};
SpriteBatch batch; // Only accessed by the GS worker, including its packet barriers.
thread_local unsigned packetDepth;
void reject(Reject why, unsigned pixels=0){
    stats.rejects[why].fetch_add(1,std::memory_order_relaxed);
    if(pixels)stats.rejectedPixels[why].fetch_add(pixels,std::memory_order_relaxed);
}
void failGxm(const char* message){
    reoRetailMark(message);
    ps2GsLatchBackendFailure(message);
    ps2GsRequestWorkerStop();
}
std::atomic<bool> rasterQuarantined{};
std::atomic<unsigned> replayDraws{};
std::atomic<unsigned long long> replayUs{};
uint32_t sourcePixel(const XbSprite& j,const Destination& d,int x,int y){
    if(j.texels.empty())return j.color;
    int u=(d.phaseX+x)/d.sx, v=(d.phaseY+y)/d.sy;
    if(d.flipX)u=j.texWidth-1-u;
    if(d.flipY)v=j.texHeight-1-v;
    uint32_t p=j.texels[v*j.texWidth+u];
    return j.modulate?xbModulate(p,j.color):p;
}
// Finish and validate the entire offscreen scene before any destination write.
bool validatedScene(const uint32_t* image,unsigned count){
    for(unsigned i=0;i<count;++i){
        const auto& j=batch.draws[i];
        for(int probe=0;probe<5;++probe){
            int x=probe==4?j.width/2:(probe&1?j.width-1:0);
            int y=probe==4?j.height/2:(probe&2?j.height-1:0);
            uint32_t expected=sourcePixel(j,batch.destinations[i],x,y);
            uint32_t got=image[(j.top+y)*xbWidth+x];
            if(expected!=got){
                rasterQuarantined.store(true,std::memory_order_relaxed);
                char line[216];
                snprintf(line,sizeof line,"GXM validation mismatch draw=%u/%u textured=%u modulate=%u xy=%d,%d expected=%08x got=%08x; replaying uncommitted batch on CPU; GXM raster disabled",
                         i+1,count,unsigned(!j.texels.empty()),unsigned(j.modulate),x,y,expected,got);
                reoRetailMark(line);
                return false;
            }
        }
    }
    return true;
}
void flushSprites(){
    if(!batch.count)return;
    const unsigned count=batch.count;
    batch.count=batch.height=0;
    if(ps2GsWorkerStopRequested())return;
    auto sceneStart=sceKernelGetProcessTimeWide();
    unsigned batchPixels=0;
    const uint32_t* image=xbRasterScene(batch.draws,count);
    if(!image){failGxm("FAIL GXM sprite draw; stopped before VRAM commit");return;}
    ++stats.readbacks;
    const bool gpu=validatedScene(image,count);
    auto start=sceKernelGetProcessTimeWide();
    for(unsigned i=0;i<count;++i){
        const auto& j=batch.draws[i];
        const auto& d=batch.destinations[i];
        const bool direct=!d.abe && !(d.ctx.test&1u) && !d.ctx.frame.fbmsk && !(d.ctx.fba&1u);
        uint32_t discarded=0;
        if(xbSpriteAccel()){
            // The target is uncached Vita memory. Read each mapped row once, then
            // operate on cached words. Charge mapped reads separately from PS2 swizzle/ROP.
            alignas(16) static uint32_t strip[8][xbWidth]; // GS worker only
            SpriteOps ops(d.vram,d.bytes,d.ctx,d.z,d.abe,d.pabe);
            unsigned long long reads=0,writes=0;
            for(int by=0;by<j.height;by+=8){
                int rows=std::min(8,j.height-by);
                auto t=sceKernelGetProcessTimeWide();
                for(int n=0;n<rows;++n){
                    if(gpu)memcpy(strip[n],image+(j.top+by+n)*xbWidth,j.width*4);
                    else for(int x=0;x<j.width;++x)strip[n][x]=sourcePixel(j,d,x,by+n);
                }
                auto u=sceKernelGetProcessTimeWide();reads+=u-t;
                for(int n=0;n<rows;++n){
                    int y=d.y+by+n;
                    if(direct&&!needsPixelDepthOrDate(d.ctx)){
                        int x=0;
                        if(d.x&1){memcpy(d.vram+ops.fb.offset(d.x,y),strip[n],4);++x;}
                        for(;x+1<j.width;x+=2)memcpy(d.vram+ops.fb.offset(d.x+x,y),strip[n]+x,8);
                        if(x<j.width)memcpy(d.vram+ops.fb.offset(d.x+x,y),strip[n]+x,4);
                    }else for(int x=0;x<j.width;++x){
                        uint32_t p=strip[n][x];ops.pixel(d.x+x,y,ops.prepare(p),p>>24);
                    }
                }
                writes+=sceKernelGetProcessTimeWide()-u;
            }
            if(gpu){readUs+=reads;commitOnlyUs+=writes;}
        }else         for(int y=0;y<j.height;++y){
            const auto* row=image+(j.top+y)*xbWidth;
            for(int x=0;x<j.width;++x){
                uint32_t p=gpu?row[x]:sourcePixel(j,d,x,y);
                if(direct){
                    auto off=GSPSMCT32::addrPSMCT32(d.block,d.stride,d.x+x,d.y+y);
                    memcpy(d.vram+off,&p,4);
                }else if(!writeNoBlend32(d.vram,d.bytes,d.ctx,d.block,d.stride,d.x+x,d.y+y,
                                      p,p>>8,p>>16,p>>24,d.abe,d.pabe))++discarded;
            }
        }
        unsigned pixels=j.width*j.height;batchPixels+=pixels;
        g_pxCalls.fetch_add(pixels,std::memory_order_relaxed);
        g_pxAlpha.fetch_add(discarded,std::memory_order_relaxed);
        if(gpu){++stats.accepted[!j.texels.empty()];stats.committedPixels+=pixels;}
        else ++replayDraws;
    }
    if(gpu){gpuExecution.pixels+=batchPixels;gpuExecution.calls+=count;gpuExecution.us+=sceKernelGetProcessTimeWide()-sceneStart;}
    if(gpu)stats.commitUs+=sceKernelGetProcessTimeWide()-start;
    else replayUs+=sceKernelGetProcessTimeWide()-start;
}
void rasterBarrier(){
    if(xbRasterEnabled()&&xbIsGsWorker())flushSprites();
}
}
void xbRasterReport(){
    char line[390];
    snprintf(line,sizeof line,"GS primitive point/line/linestrip/triangle/strip/fan/sprite/invalid=%llu/%llu/%llu/%llu/%llu/%llu/%llu/%llu",
        stats.classes[0].load(),stats.classes[1].load(),stats.classes[2].load(),stats.classes[3].load(),
        stats.classes[4].load(),stats.classes[5].load(),stats.classes[6].load(),stats.classes[7].load());
    reoRetailMark(line);
    snprintf(line,sizeof line,"GS GPU committed solid/textured=%llu/%llu pixels=%llu targetReadbacks=%llu commitUs=%llu texDecodeUs=%llu",
        stats.accepted[0].load(),stats.accepted[1].load(),stats.committedPixels.load(),stats.readbacks.load(),stats.commitUs.load(),stats.decodeUs.load());
    reoRetailMark(line);
    const char* names[]={"disabled","class","owner","clipped","size","frame","depth","DATE","depthAndDATE","texture","alias"};
    unsigned long long total=0;
    int n=snprintf(line,sizeof line,"GS fallback draws/pixels");
    for(unsigned i=0;i<RejectCount;++i){
        auto hits=stats.rejects[i].load();total+=hits;
        n+=snprintf(line+n,sizeof(line)-n," %s=%llu/%llu",names[i],hits,stats.rejectedPixels[i].load());
    }
    snprintf(line+n,sizeof(line)-n," total=%llu",total);reoRetailMark(line);
    if(rasterQuarantined.load()){snprintf(line,sizeof line,"GS raster CPU recovery replayed=%u replayUs=%llu",replayDraws.load(),replayUs.load());reoRetailMark(line);}
    xbRasterTransportReport();reportSpritePaths();
}
