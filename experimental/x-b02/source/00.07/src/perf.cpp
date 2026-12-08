#include "perf.h"
#include "retail_boot_trace.h"
#include "vu_whole_program.h"
#include "vu_specialized_route.h"
#include "vu_native_geometry_route.h"
#include <psp2/kernel/threadmgr.h>
#include <cstdio>
MetricTotal xbTotals[MetricCount];
namespace {
std::atomic<unsigned> ra[16]{}, hits[16]{}, overflow{};
std::atomic<int> roles[4]{};
}
bool xbFlag(const char* name){
 char path[128]; snprintf(path,sizeof(path),"ux0:data/REOXRT001/%s.flag",name);
 if(auto f=fopen(path,"rb")){fclose(f);return true;}return false;
}
void xbCpuRole(unsigned role){ if(!roles[role].load(std::memory_order_relaxed))roles[role].store(sceKernelGetThreadId()); }
void xbSleepRa(uint32_t pc){
 for(unsigned i=0;i<16;++i){unsigned empty=0;
 if(ra[i].load()==pc || ra[i].compare_exchange_strong(empty,pc) || empty==pc){++hits[i];return;}}
 ++overflow;
}
extern unsigned xbCompletedFrames(),xbPresentedFrames();
static MetricTotal geometry;
void xbNativeLaunch(uint64_t us){++geometry.calls; geometry.us.fetch_add(us);}
void xbPerfReport(){
 static const char* names[]={"sleep","wake","alarmSet","alarmCb","alarmLate","acquire","contended","edgeSample","nestedDMA","vbHandler","vif","vuWhole","vuMixed","vuInterp","gif","raster","publish","copy","scale","submit","hostWait","reuse","quad","quadFallback","edgeCallsBatched"};
 char line[512];
 for(int i=0;i<MetricCount;){int n=snprintf(line,sizeof(line),"perf calls/us");
 for(int j=0;j<6 && i<MetricCount;++j,++i)n+=snprintf(line+n,sizeof(line)-n," %s=%llu/%llu",names[i],xbTotals[i].calls.load(),xbTotals[i].us.load());reoRetailMark(line);}
 int n=snprintf(line,sizeof(line),"sleepRA");for(int i=0;i<16 && ra[i].load();++i)n+=snprintf(line+n,sizeof(line)-n," %08x=%u",ra[i].load(),hits[i].load());
 snprintf(line+n,sizeof(line)-n," overflow=%u wholeRegistered=%u",overflow.load(),vu_whole_program::registeredProgramCount());reoRetailMark(line);
 snprintf(line,sizeof(line),"GS validPublications=%u newPresents=%u",xbCompletedFrames(),xbPresentedFrames());reoRetailMark(line);
 snprintf(line,sizeof(line),"VU specializedRegistered=%u nativeRegistered=%u nativeLaunches/us=%llu/%llu",vu_specialized::registeredProgramCount(),vu_native_geometry::registeredProgramCount(),geometry.calls.load(),geometry.us.load());reoRetailMark(line);
 n=snprintf(line,sizeof(line),"threadCPU-us present/game/GS/IRQ");
 for(auto& role:roles){SceKernelThreadInfo info{};info.size=sizeof(info);int id=role.load(); long long us=id && sceKernelGetThreadInfo(id,&info)>=0?(long long)info.runClocks:-1;
 n+=snprintf(line+n,sizeof(line)-n," %lld",us);}reoRetailMark(line);
}
