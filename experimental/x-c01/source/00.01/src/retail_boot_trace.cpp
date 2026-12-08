#include "session.h"
#include "mesh_metrics.h"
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
namespace { constexpr char path[]="ux0:data/REOXNR001/logs/retail-xc01-00.01.txt"; }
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
std::atomic<uint64_t> lastAdmitUs{},lastGateUs{};
void xbSimulationStep(){++simulationSteps;lastAdmitUs=sceKernelGetProcessTimeWide();}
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
int sessionLog=-1;
bool xbStartSessionLog() {
    sceIoMkdir("ux0:data/REOXNR001", 0777);
    sceIoMkdir("ux0:data/REOXNR001/logs", 0777);
    int fd=sceIoOpen(path,SCE_O_WRONLY|SCE_O_CREAT|SCE_O_TRUNC,0666);
    if(fd<0) return false;
    sessionLog=fd;
    return true;
}
bool reoRetailTraceBegin() {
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
    // Serialize a single complete record. Keep the descriptor open through normal power restoration.
    int fd=sessionLog;
    bool early=fd<0;if(early)fd=sceIoOpen(path,SCE_O_WRONLY|SCE_O_APPEND|SCE_O_CREAT,0666);
    if(fd<0)return;
    static const auto epoch=sceKernelGetProcessTimeWide();
    char line[1400];int count=snprintf(line,sizeof line,"[+%llu us] %s\n",(unsigned long long)(sceKernelGetProcessTimeWide()-epoch),message);
    if(count>0)sceIoWrite(fd,line,std::min<int>(count,sizeof(line)-1));
    if(early)sceIoClose(fd);
    }
    if(!strncmp(message,"heartbeat ",10)){
        static unsigned samples=0;++samples;int level=xbLogLevel();
        extern void xbCriticalReport();extern void xbQueueReport();
        if(level==2 || samples%6==1){xbCriticalReport();xbQueueReport();xbPowerReport();xbPerfReport();}
        if(level==2 || (level==1 && samples%6==1)){xbCandidateReport();xbRasterReport();}
        if(level==2 || samples%6==1)xbPadReport();
        if(level==2){xbCardReport();xbMovieReport();xbReportTextureHotpaths();}
    }
}
namespace ps2_sched {int debugLastOwner();int debugWaitingWorkers();}
namespace {std::atomic<uint32_t> sceneWord{},sceneChanges{},simTickA{},simTickB{};}
void xbState(unsigned mode,unsigned gateB,unsigned paired,unsigned gateA,unsigned ticks,unsigned ticksB){
    lastGateUs=sceKernelGetProcessTimeWide();
    auto value=mode|(gateB<<8)|(paired<<16)|(gateA<<24);
    if(sceneWord.exchange(value)!=value)++sceneChanges;
    simTickA=ticks;simTickB=ticksB;
}
namespace {std::atomic<uint32_t> gateYes[8]{},gateNo[8]{},lastGate[8]{};}
void xbGate(unsigned i,bool taken,unsigned v0,unsigned v1,unsigned a0){
    (taken?gateYes[i]:gateNo[i]).fetch_add(1,std::memory_order_relaxed);
    lastGate[i]=(v0&255)|((v1&255)<<8)|((a0&255)<<16);
}
void xbCriticalReport(){
    char mesh[360];snprintf(mesh,sizeof(mesh),"XC01 mode=%u static/rigid/multi calls=%u/%u/%u cpuLoopWallUs=%llu/%llu/%llu meshCommitBytes=%llu assetHit/Miss=%u/%u projectedHit/Miss=%u/%u",unsigned(xcNative()),xc::loops[0].load(),xc::loops[1].load(),xc::loops[2].load(),xc::loopUs[0].load(),xc::loopUs[1].load(),xc::loopUs[2].load(),xc::writtenBytes.load(),xc::assetHit.load(),xc::assetMiss.load(),xc::projectionHit.load(),xc::projectionMiss.load());reoRetailMark(mesh);
    snprintf(mesh,sizeof(mesh),"XC01 meshStreams/vertices/assembledTris=%u/%u/%u bulkTris=%u referenceTags/layout/topology=%u/%u/%u",xc::streams.load(),xc::vertices.load(),xc::submitted.load(),xc::bulkTris.load(),xc::genericTags.load(),xc::layoutFallback.load(),xc::shapeFallback.load());reoRetailMark(mesh);
    snprintf(mesh,sizeof mesh,"XC01 published room/rigid/multi=%u/%u/%u matched/missedStreams=%u/%u GXM calls/indexRefs/reused=%u/%u/%u attributeHit/Miss=%u/%u",xc::published[0].load(),xc::published[1].load(),xc::published[2].load(),xc::matched.load(),xc::missed.load(),xc::drawCalls.load(),xc::indexTotal.load(),xc::indexReuse.load(),xc::uploadHit.load(),xc::uploadMiss.load());reoRetailMark(mesh);
    snprintf(mesh,sizeof mesh,"XC01 TFX accepted bridge/packet=%u/%u rejected=%u/%u VU declined static/rigid/multi=%u/%u/%u poseHit/Miss=%u/%u savedPairs=%llu immutableGPU hit/miss/insert=%u/%u/%u",xc::cacheQueued.load(),xc::packetQueued.load(),xc::cacheFallback.load(),xc::packetFallback.load(),xc::declined[0].load(),xc::declined[1].load(),xc::declined[2].load(),xc::poseHit.load(),xc::poseMiss.load(),xc::savedPairs.load(),xc::bufferHit.load(),xc::bufferMiss.load(),xc::bufferInsert.load());reoRetailMark(mesh);
    char msg[500];int n=snprintf(msg,sizeof msg,"XB17 scenario task/active/admitted=%llu/%llu/%llu gates[T/F:lastA0V1V0]",taskTicks.load(),gameplayTicks.load(),simulationSteps.load());
    for(unsigned i=0;i<8;++i)n+=snprintf(msg+n,sizeof(msg)-n," %u/%u:%06x",gateYes[i].load(),gateNo[i].load(),lastGate[i].load());
    reoRetailMark(msg);
    uint64_t ga=lastGateUs.load(),ad=lastAdmitUs.load(),now=sceKernelGetProcessTimeWide();
    snprintf(msg,sizeof msg,"XB17 last scenario gate/admission ageMs=%lld/%lld",ga?(long long)((now-ga)/1000):-1ll,ad?(long long)((now-ad)/1000):-1ll);reoRetailMark(msg);
    snprintf(msg,sizeof msg,"XB17 scenario mode/gateB/paired/gateA packedLE=%08x transitions=%u guestTicks=%u/%u lastGuestOwner=%d waitingWorkers=%d",sceneWord.load(),sceneChanges.load(),simTickA.load(),simTickB.load(),ps2_sched::debugLastOwner(),ps2_sched::debugWaitingWorkers());reoRetailMark(msg);
}

