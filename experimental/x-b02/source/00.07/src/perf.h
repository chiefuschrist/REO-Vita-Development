#pragma once
#include <atomic>
#include <cstdint>
#include <psp2/kernel/processmgr.h>
enum Metric { Sleep,Wake,Alarm,Callback,Late,Lock,Contended,EdgeSample,Nested,Vblank,Vif,Whole,Mixed,Interp,Gif,Raster,Publish,Copy,Scale,Submit,Wait,Reuse,Quad,QuadFallback,EdgeBatch,MetricCount };
struct MetricTotal { std::atomic<unsigned long long> calls{},us{}; };
extern MetricTotal xbTotals[MetricCount];
inline void xbAdd(Metric m,uint64_t elapsed=0,unsigned calls=1){
    xbTotals[m].calls.fetch_add(calls,std::memory_order_relaxed);
    xbTotals[m].us.fetch_add(elapsed,std::memory_order_relaxed);
}
struct XbTimer {
    Metric metric; bool active; uint64_t start;
    explicit XbTimer(Metric m,bool on=true):metric(m),active(on),start(on?sceKernelGetProcessTimeWide():0){}
    ~XbTimer(){if(active)xbAdd(metric,sceKernelGetProcessTimeWide()-start);}
};
void xbSleepRa(uint32_t);
void xbCpuRole(unsigned);
void xbPerfReport();
bool xbFlag(const char*);
