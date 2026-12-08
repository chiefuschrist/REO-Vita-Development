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
namespace { constexpr char path[]="ux0:data/REOXRT001/logs/retail-boot-xb02-00.08.txt"; }
bool reoRetailTraceBegin() {
    sceIoMkdir("ux0:data/REOXRT001", 0777);
    sceIoMkdir("ux0:data/REOXRT001/logs", 0777);
    int fd=sceIoOpen(path,SCE_O_WRONLY|SCE_O_CREAT|SCE_O_TRUNC,0666);
    if(fd<0) return false;
    if(sceIoClose(fd)<0)return false;
    reoRetailMark(xbRasterEnabled() ? "mode GXM sprite raster requested; GS worker owns context; CPU scanout" : "mode software GS raster");
    if(xbFlag("defer-gs-pace"))setenv("REO_GS_DISPATCH_PACE","2",1);
    if(xbFlag("original-vu"))setenv("REO_VU_SPECIALIZED","0",1);
    return true;
}
extern void xbReportTextureHotpaths();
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
    if (std::strncmp(message,"heartbeat ",10)==0) {xbReportTextureHotpaths();xbPerfReport();xbRasterReport();}
}
