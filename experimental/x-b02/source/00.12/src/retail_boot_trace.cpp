#include "xb_raster.h"
#include "perf.h"
#include "boot_event.h"
#include "retail_boot_trace.h"
#include <psp2/io/fcntl.h>
#include <psp2/io/stat.h>
#include <cstring>
#include <mutex>
#include <cstdlib>
#include <cstdio>
namespace { constexpr char path[]="ux0:data/REOXRT001/logs/retail-boot-xb02-00.12.txt"; }
bool xbSpriteAccel(){static const bool active=!xbFlag("sprite-reference");return active;}
bool reoRetailTraceBegin() {
    sceIoMkdir("ux0:data/REOXRT001", 0777);
    sceIoMkdir("ux0:data/REOXRT001/logs", 0777);
    int fd=sceIoOpen(path,SCE_O_WRONLY|SCE_O_CREAT|SCE_O_TRUNC,0666);
    if(fd<0) return false;
    if(sceIoClose(fd)<0)return false;
    reoRetailMark(xbRasterEnabled() ? "mode GXM sprite raster requested; GS worker owns context; CPU scanout" : "mode software GS raster");
    char flags[384];
    int used=snprintf(flags,sizeof flags,"sprite acceleration=%s flags",xbSpriteAccel()?"00.09":"00.08 reference");
    for(const char* flag:{"auto-title-start","fast-boot","skip-intro-movie","no-save-boot","sprite-reference","gxm-raster","gxm-present","defer-gs-pace","legacy-present","legacy-dispatch","original-vu","original-quad","original-hotpaths"})
        used+=snprintf(flags+used,sizeof(flags)-used," %s=%d",flag,xbFlag(flag));
    reoRetailMark(flags);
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
    if (std::strncmp(message,"heartbeat ",10)==0) {xbReportTextureHotpaths();xbPerfReport();xbRasterReport();xbCardReport();xbMovieReport();xbPadReport();}
}
