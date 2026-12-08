#include "xb_raster.h"
#include "perf.h"
#include "boot_event.h"
#include "retail_boot_trace.h"
#include <psp2/io/fcntl.h>
#include <psp2/io/stat.h>
#include <cstring>
#include <mutex>
#include <psp2/kernel/sysmem.h>
#include "geometry.h"
#include <cstdlib>
#include <cstdio>
namespace { constexpr char path[]="ux0:data/REOXRT001/logs/retail-boot-xb02-00.16.txt"; }
bool xbFlagCpuSprites(){static const bool on=xbFlag("cpu-sprites") || !xbFlag("resident-fills");return on;}
bool xbResidentMode(){static const bool on=xbFlag("gxm-resident") && xbFlag("gxm-geometry");return on;}
bool xbGpuFirst(){static const bool on=xbResidentMode() && xbFlag("gpu-first");return on;}
bool xbLowCost(){static const bool on=xbFlag("low-cost");return on;}
unsigned xbCacheMiB(){static const unsigned n=xbFlag("cache16")?16:xbFlag("cache4")?4:xbGpuFirst()?8:2;return n;}
bool xbCoarseTexture(){static const bool on=xbFlag("coarse-texture");return on || xbLowCost();}
bool xbFastGeometry(){static const bool on=xbFlag("fast-geometry");return on;}
bool xbGpuGeometry(){static const bool on=xbFlag("gxm-geometry");return on;}
namespace {
std::atomic<uint64_t> walkRecords{},walkChunks{},walkUs{},taskTicks{},taskBins[6]{};
std::atomic<uint64_t> primitiveEpoch{},sceneSnapshots{},imageBins[6]{};
std::atomic<uint64_t> gameplayImages{},gameplayTicks{},gameplayBins[6]{},simulationSteps{};
uint64_t lastTask,lastImage,lastGameplay;
unsigned latencyBin(uint64_t delta){return delta<=250000?0:delta<=500000?1:delta<=1000000?2:delta<=2000000?3:delta<=5000000?4:5;}
}
uint64_t xbKickCount(){return primitiveEpoch.load();}
bool xbScenarioActive(){return gameplayTicks.load()!=0;}
void xbGeometryKick(){primitiveEpoch.fetch_add(1,std::memory_order_relaxed);}
void xbValidFrame(){
    static uint64_t last=0;
    const auto epoch=primitiveEpoch.load(std::memory_order_relaxed);
    if(last!=epoch){last=epoch;++sceneSnapshots;if(gameplayTicks.load())++gameplayImages;}
}
void xbSimulationStep(){++simulationSteps;}
void xbGameplayTick(){
    auto now=sceKernelGetProcessTimeWide();
    if(lastGameplay)++gameplayBins[latencyBin(now-lastGameplay)];
    lastGameplay=now;++gameplayTicks;
}
void xbNewFrame(){
    auto now=sceKernelGetProcessTimeWide();
    if(lastImage)++imageBins[latencyBin(now-lastImage)];
    lastImage=now;
}
void xbWalkWork(unsigned n,uint64_t us){walkRecords+=n;++walkChunks;walkUs+=us;}
namespace {std::atomic<uint64_t> heapRecords[4]{},heapUs{};}
void xbHeapWork(unsigned kind,unsigned count,uint64_t us){heapRecords[kind]+=count;heapUs+=us;}
void xbScenarioTick(){
    auto now=sceKernelGetProcessTimeWide();
    if(lastTask){auto delta=now-lastTask;++taskBins[latencyBin(delta)];}
    lastTask=now;++taskTicks;
}
extern void xbGeometryReport();
void xbPacketGroupCounts(uint64_t&,uint64_t&);
namespace {std::atomic<uint64_t> resourceUnits[4]{};}
void xbBulkWork(unsigned which,unsigned units){resourceUnits[which]+=units;}
uint64_t xbAdmittedSteps(){return simulationSteps.load();}
uint64_t xbCompletedGameplayImages(){return gameplayImages.load();}
void xbCandidateReport(){
    char line[340];
    snprintf(line,sizeof line,"XB15 resource wordCopyBytes/fillBytes/chunkRecords=%llu/%llu/%llu completedGameplayGeometryPublications=%llu",
        resourceUnits[0].load(),resourceUnits[1].load(),resourceUnits[2].load(),gameplayImages.load());reoRetailMark(line);
    snprintf(line,sizeof line,"XB15 heap prefixes vacant/gap/asc/desc=%llu/%llu/%llu/%llu us=%llu",
        heapRecords[0].load(),heapRecords[1].load(),heapRecords[2].load(),heapRecords[3].load(),heapUs.load());reoRetailMark(line);
    snprintf(line,sizeof line,"XB16 packed resource copy 001d7da4 bytes=%llu",resourceUnits[3].load());reoRetailMark(line);
    uint64_t groups,followers;xbPacketGroupCounts(groups,followers);
    snprintf(line,sizeof line,"XB15 multi-packet groups=%llu additionalPackets=%llu",groups,followers);reoRetailMark(line);
    SceKernelFreeMemorySizeInfo mem{};mem.size=sizeof mem;
    int rc=sceKernelGetFreeMemorySize(&mem);
    snprintf(line,sizeof line,"XB15 recordWalk chunks/records/us=%llu/%llu/%llu scenarioTask6191b0=%llu intervalBins[.25/.5/1/2/5/>5s]=%llu,%llu,%llu,%llu,%llu,%llu freeUser/CDRAM=%d/%d",
        walkChunks.load(),walkRecords.load(),walkUs.load(),taskTicks.load(),taskBins[0].load(),taskBins[1].load(),taskBins[2].load(),taskBins[3].load(),taskBins[4].load(),taskBins[5].load(),rc<0?-1:mem.size_user,rc<0?-1:mem.size_cdram);
    reoRetailMark(line);
    snprintf(line,sizeof line,"XB15 validPublicationsWithNewGeometry=%llu newPresentIntervalBins[.25/.5/1/2/5/>5s]=%llu,%llu,%llu,%llu,%llu,%llu",
        sceneSnapshots.load(),imageBins[0].load(),imageBins[1].load(),imageBins[2].load(),imageBins[3].load(),imageBins[4].load(),imageBins[5].load());
    reoRetailMark(line);
    snprintf(line,sizeof line,"XB15 activeGameplayUpdates619bb0=%llu admittedSimulationSteps619d30=%llu intervalBins[.25/.5/1/2/5/>5s]=%llu,%llu,%llu,%llu,%llu,%llu",
        gameplayTicks.load(),simulationSteps.load(),gameplayBins[0].load(),gameplayBins[1].load(),gameplayBins[2].load(),gameplayBins[3].load(),gameplayBins[4].load(),gameplayBins[5].load());
    reoRetailMark(line);xbGeometryReport();
}
bool xbSpriteAccel(){static const bool active=!xbFlag("sprite-reference");return active;}
bool reoRetailTraceBegin() {
    sceIoMkdir("ux0:data/REOXRT001", 0777);
    sceIoMkdir("ux0:data/REOXRT001/logs", 0777);
    int fd=sceIoOpen(path,SCE_O_WRONLY|SCE_O_CREAT|SCE_O_TRUNC,0666);
    if(fd<0) return false;
    if(sceIoClose(fd)<0)return false;
    reoRetailMark(xbGpuGeometry() ? "mode GXM gameplay geometry requested; GS worker owns context" : xbRasterEnabled() ? "mode GXM sprite raster requested; GS worker owns context" : "mode software GS raster");
    char flags[1024];
    int used=snprintf(flags,sizeof flags,"sprite acceleration=%s flags",xbSpriteAccel()?"00.09":"00.08 reference");
    for(const char* flag:{"gpu-first","low-cost","direct-display","resident-fills","cache4","cache16","capture-gs","replay-gs","cpu-sprites","gxm-resident","gxm-qualify","gxm-probe-only","coarse-texture","fast-geometry","gxm-geometry","fast-load","perf-mode","auto-title-start","fast-boot","skip-intro-movie","no-save-boot","sprite-reference","gxm-raster","gxm-present","defer-gs-pace","legacy-present","legacy-dispatch","original-vu","original-quad","original-hotpaths"})
        used+=snprintf(flags+used,sizeof(flags)-used," %s=%d",flag,xbFlag(flag));
    reoRetailMark(flags);
    reoRetailMark(xbFlagCpuSprites()?"XB16 resolved sprites=CPU":"XB16 resolved sprites=CPU plus eligible solid fills on existing GPU target");
    if(xbFlag("defer-gs-pace"))setenv("REO_GS_DISPATCH_PACE","2",1);
    if(xbFlag("original-vu"))setenv("REO_VU_SPECIALIZED","0",1);
    return true;
}
extern void xbReportTextureHotpaths();
extern void xbCardReport();
extern void xbMovieReport();
extern void xbPadReport();
void reoRetailMark(const char* message) {
    {static std::mutex serialize;std::lock_guard<std::mutex> guard(serialize);
    int fd=sceIoOpen(path,SCE_O_WRONLY|SCE_O_APPEND,0666);
    if(fd<0) { std::fprintf(stderr,"Retail boot trace open failed: %s\n",message); return; }
    static const auto epoch= sceKernelGetProcessTimeWide();
    char stamp[48];int len=snprintf(stamp,sizeof(stamp),"[+%llu us] ",(unsigned long long)(sceKernelGetProcessTimeWide()-epoch));sceIoWrite(fd,stamp,len);
    auto n=std::strlen(message);
    auto wrote=sceIoWrite(fd,message,n);
    auto newline=sceIoWrite(fd,"\n",1);
    auto closed=sceIoClose(fd);
    if(wrote!=static_cast<int>(n)||newline!=1||closed<0)
        std::fprintf(stderr,"Retail boot trace write failed: %s\n",message);
    }
    if (std::strncmp(message,"heartbeat ",10)==0) {static const bool compact=xbFlag("perf-mode");static unsigned samples=0;xbCandidateReport();if(compact && (++samples%6)!=1){xbPerfReport();return;}xbReportTextureHotpaths();xbPerfReport();xbRasterReport();xbCardReport();xbMovieReport();xbPadReport();}
}
