#include "oracle.hpp"
#include "storage.hpp"
#include <psp2/fiber.h>
#include <psp2/sysmodule.h>
#include <psp2/kernel/threadmgr.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/sysmem.h>
#include <psp2/io/stat.h>
#include <psp2/power.h>
#include <psp2/kernel/cpu.h>
#include <cstddef>
#include <malloc.h>
#include <algorithm>
#include <atomic>
#include <cinttypes>
#include <cstdarg>
#include <cstdlib>
#include <ctime>
#include <exception>

namespace {
constexpr unsigned stackBytes=128*1024, guard=128;
constexpr unsigned ping=1, sleepRequest=2, cancel=3, raw=4;
constexpr unsigned warm=32, batches=11, perBatch=256, total=warm+batches*perBatch;
constexpr uint32_t stop=0xffffffff;
FILE* logFile;
char runPath[128];
std::atomic<unsigned> checkpoint{},phase{};
SceUID carrier;
uint64_t now(){return sceKernelGetProcessTimeWide();}
void note(const char* fmt,...) {
    va_list args;va_start(args,fmt);vfprintf(logFile,fmt,args);va_end(args);
    fputc('\n',logFile);fflush(logFile);
}
[[noreturn]] void fail(const char* what,int rc) {
    note("FAIL first=%s rc=0x%08x phase=%u step=%u; process teardown retains live contexts",what,unsigned(rc),phase.load(),checkpoint.load());
    sceKernelExitProcess(1);std::abort();
}
void check(bool ok,const char* what){if(!ok)fail(what,-1);}
int checked(int rc,const char* what){if(rc<0)fail(what,rc);return rc;}
void waitSem(SceUID sem){SceUInt timeout=3000000;checked(sceKernelWaitSema(sem,1,&timeout),"wait semaphore");}
void post(SceUID sem){checked(sceKernelSignalSema(sem,1),"signal semaphore");}
SceUID makeSem(const char* name){return checked(sceKernelCreateSema(name,0,0,1,nullptr),"create semaphore");}
SceUID worker(const char* name,SceKernelThreadEntry entry,int mask) {
    auto id=checked(sceKernelCreateThread(name,entry,sceKernelGetThreadCurrentPriority(),65536,0,mask,nullptr),"create worker");
    checked(sceKernelStartThread(id,0,nullptr),"start worker");return id;
}
void join(SceUID id){SceUInt timeout=4000000;int rc=-1;
    checked(sceKernelWaitThreadEnd(id,&rc,&timeout),"join worker");check(rc==0,"worker result");
    checked(sceKernelDeleteThread(id),"delete worker");
}
void memory(const char* stage){SceKernelFreeMemorySizeInfo m{};m.size=sizeof m;
    int rc=sceKernelGetFreeMemorySize(&m);note("memory %s rc=%d user=%d cdram=%d contiguous=%d",stage,rc,m.size_user,m.size_cdram,m.size_phycont);}
std::array<int,4> clocks(const char* stage){
    std::array<int,4> v{scePowerGetArmClockFrequency(),scePowerGetGpuClockFrequency(),scePowerGetBusClockFrequency(),scePowerGetGpuXbarClockFrequency()};
    note("clocks %s API MHz arm/gpu/bus/xbar=%d/%d/%d/%d",stage,v[0],v[1],v[2],v[3]);return v;
}
struct alignas(8) Pattern {uint32_t g[7],pad;uint64_t d[8];};
static_assert(offsetof(Pattern,d)==32 && sizeof(Pattern)==96);
extern "C" int fiber_abi_call(int(*)(void*),void*,const Pattern*,Pattern*);
int abi(int(*fn)(void*),void* data,unsigned seed){
    Pattern want{},got{};
    for(unsigned i=0;i<7;++i)want.g[i]=0x78c50000u^(seed*39+i);
    for(unsigned i=0;i<8;++i)want.d[i]=(uint64_t(seed+i)<<40)^(0xffeeddccbbaa9988ull-i);
    int rc=fiber_abi_call(fn,data,&want,&got);
    if(memcmp(&want,&got,sizeof want)){
        for(unsigned i=0;i<7;++i)if(want.g[i]!=got.g[i])note("GPR index=%u expected=%08x actual=%08x",i,want.g[i],got.g[i]);
        for(unsigned i=0;i<8;++i)if(want.d[i]!=got.d[i])note("d%u expected=%016llx actual=%016llx",8+i,(unsigned long long)want.d[i],(unsigned long long)got.d[i]);
        fail("callee-preserved register mismatch",rc);
    }
    return rc;
}
inline uint32_t fpscr(){uint32_t v;asm volatile("vmrs %0,fpscr":"=r"(v));return v;}
inline void setfp(uint32_t v){asm volatile("vmsr fpscr,%0"::"r"(v):"memory");}
constexpr unsigned rounding=3u<<22;
struct Local {unsigned id,depth;};
thread_local Local logical{99,0};
thread_local unsigned tlsMarker=0;
const unsigned* carrierTlsAddress=nullptr;
struct Fiber {
    alignas(128) SceFiber obj{};
    uint8_t* alloc=nullptr;
    char name[16]{};
    bool live=false,terminal=false;
    unsigned id=0,seq=0,destructed=0,caught=0,initialUse=0,last=0,rawBefore=0,rawAfter=0;
    uint32_t control=0;
    Local saved{};
    uintptr_t minSp=UINTPTR_MAX;
    bool guards()const{
        for(unsigned i=0;i<guard;++i)if(alloc[i]!=0xd3 || alloc[guard+stackBytes+i]!=0xd3)return false;
        return true;
    }
    unsigned used()const{unsigned i=0;while(i<stackBytes && alloc[guard+i]==0xa5)++i;return stackBytes-i;}
    void init(unsigned index,SceFiberEntry* entry){
        check(!live && alloc,"init ownership");
        id=index;seq=destructed=caught=last=0;minSp=UINTPTR_MAX;terminal=false;
        saved={id,0};control=(fpscr()&~rounding)|((id+1)<<22);
        memset(alloc,0xd3,stackBytes+2*guard);memset(alloc+guard,0xa5,stackBytes);
        memset(&obj,0,sizeof obj);snprintf(name,sizeof name,"r04-%u",id);
        int rc=_sceFiberInitializeImpl(&obj,name,entry,id,alloc+guard,stackBytes,nullptr);
        note("init id=%u rc=%08x",id,unsigned(rc));checked(rc,"fiber initialize");
        live=true;initialUse=used();check(guards(),"initialization guard");
    }
    void release(){
        check(live && terminal && sceKernelGetThreadId()==carrier,"finalize ownership");
        unsigned peak=used();check(guards(),"pre-finalize guard");
        int rc=sceFiberFinalize(&obj);
        note("finalize id=%u rc=%08x stack=%u initFilled=%u touchedEstimate=%u sampledDepth=%u destructors=%u",id,unsigned(rc),stackBytes,initialUse,peak,minSp==UINTPTR_MAX?0:unsigned(uintptr_t(alloc+guard+stackBytes)-minSp),destructed);
        checked(rc,"finalize");check(guards(),"post-finalize guard");live=false;
    }
    void sample(const volatile unsigned* local){
        uintptr_t sp;asm volatile("mov %0,sp":"=r"(sp));
        const auto lo=uintptr_t(alloc+guard),hi=lo+stackBytes;
        check(sp>=lo && sp<hi && !(sp&7) && uintptr_t(local)>=lo && uintptr_t(local)<hi,"stack range/alignment");
        minSp=std::min(minSp,sp);
    }
} fibers[2];
struct Call {Fiber* f;uint32_t send,next;};
static_assert(offsetof(Fiber,obj)==0 && offsetof(Call,send)==4 && offsetof(Call,next)==8);
extern "C" int probe_run(void*);
extern "C" int probe_return(void*);
struct End {};
struct Frame {
    Fiber& f;
    explicit Frame(Fiber& x):f(x){++logical.depth;}
    ~Frame(){--logical.depth;++f.destructed;}
};
constexpr uint32_t answer(uint32_t v){return v^0x51aa3800u;}
__attribute__((noinline)) void inner(Fiber& f,uint32_t cmd){
    Frame frame(f);
    volatile unsigned sentinel=0xaabb4500u+f.id;
    unsigned previous=0;
    for(unsigned iteration=0;iteration<100;++iteration){
        f.sample(&sentinel);
        check(sentinel==0xaabb4500u+f.id && sceKernelGetThreadId()==carrier &&
              &tlsMarker==carrierTlsAddress && logical.id==f.id && logical.depth==2 && (fpscr()&rounding)==((f.id+1)<<22) && tlsMarker==0x63,"nested context identity");
        check((cmd>>8)==++previous,"resume argument sequence");
        if((cmd&255)==cancel){f.last=cmd;throw End{};}
        check(!std::uncaught_exceptions(),"park during exception");
        check((cmd&255)==ping || (cmd&255)==sleepRequest || (cmd&255)==raw,"unrecognized fiber request");
        f.saved=logical;f.control=fpscr();
        Call call{&f,answer(cmd),0};
        checked(abi(probe_return,&call,100+f.id),"fiber return");
        // For the raw probe the carrier deliberately omitted its FP install.
        if((cmd&255)==raw)f.rawAfter=fpscr()&rounding;
        setfp(f.control);
        check((fpscr()&rounding)==(f.control&rounding),"explicit FPSCR restore");
        cmd=call.next;
    }
    fail("fiber iteration budget",-1);
}
void entry(uint32_t id,uint32_t arg){
    check(id<2,"init argument");
    Fiber& f=fibers[id];setfp(f.control);volatile unsigned top=id;f.sample(&top);
    try{Frame frame(f);inner(f,arg);}
    catch(const End&){++f.caught;}
    check(logical.depth==0 && f.destructed==2 && f.caught==1 && !std::uncaught_exceptions(),"cancel unwind");
    f.terminal=true;uint32_t ignored=0;
    checked(sceFiberReturnToThread(answer(f.last),&ignored),"terminal return");
    fail("resumed terminal context",-1);
}
void drive(Fiber& f,unsigned op,bool observeRaw=false){
    check(f.live && !f.terminal && sceKernelGetThreadId()==carrier && logical.id==99,"carrier ownership");
    uint32_t savedFp=fpscr();auto savedLocal=logical;
    logical=f.saved;if(!observeRaw)setfp(f.control);
    uint32_t msg=(++f.seq<<8)|op;
    Call call{&f,msg,0};
    int rc=abi(probe_run,&call,555+f.id);
    auto observed=fpscr();logical=savedLocal;setfp(savedFp);
    checked(rc,"fiber run");check(call.next==answer(msg) && f.guards() && logical.id==99 && logical.depth==0 &&
                                 (fpscr()&rounding)==(savedFp&rounding),"carrier return state");
    if(op==raw)f.rawBefore=observed&rounding;
    if(observeRaw)note("raw FPSCR id=%u expectedContext=%08x carrierObservedAfterPark=%08x fiberObservedOnResume=%08x carrierBeforeResume=%08x",
                        f.id,f.control&rounding,f.rawBefore,f.rawAfter,savedFp&rounding);
}
SceUID go,ack;
std::atomic<unsigned> eventCount{};
int external(SceSize,void*){waitSem(go);++eventCount;post(ack);return 0;}
struct Device {
    bool before(Step s,const Policy& p){
        ++checkpoint;auto& f=fibers[s.id];
        switch(s.op){
        case Op::start: f.init(s.id,entry);break;
        case Op::sleep: check(p.owner==int(s.id),"sleep owner");drive(f,sleepRequest);break;
        case Op::external: {
            check(p.slots[s.id].state==State::sleeping && p.slots[s.id].suspended,"external gate");
            auto before=eventCount.load();
            auto peer=worker("r04-external",external,0);
            post(go);waitSem(ack);join(peer);check(eventCount==before+1,"external progress");
            break;
        }
        case Op::cancel: drive(f,cancel);check(f.terminal,"terminal reply");break;
        case Op::retire: f.release();break;
        default: break;
        }
        return true;
    }
    bool after(Step s,const Policy& p){
        if(s.op==Op::pick && p.owner>=0){
            auto& f=fibers[p.owner];
            if(!f.seq){drive(f,raw);drive(f,ping,true);}
            else drive(f,ping);
        }
        return true;
    }
};
uint32_t payload(uint32_t v){return (v*2654435761u)^0x73ac42u;}
std::atomic<uint32_t> sent{},received{};
unsigned peerRounds=0,fiberRounds=0;
int peerCpu=-1,peerMask=0;
int pingPeer(SceSize,void*){
    peerCpu=sceKernelGetCpuId();peerMask=sceKernelGetThreadCpuAffinityMask(sceKernelGetThreadId());
    for(unsigned i=0;i<total;++i){waitSem(go);uint32_t v=sent.load();check(v==i+1,"timing semaphore request");received.store(payload(v));++peerRounds;post(ack);}
    return 0;
}
void timingEntry(uint32_t id,uint32_t arg){
    Fiber& f=fibers[id];
    volatile unsigned stackMarker=id;f.sample(&stackMarker);
    for(unsigned i=0;i<total;++i){
        check(arg==i+1,"timing fiber request");++fiberRounds;
        checked(sceFiberReturnToThread(payload(arg),&arg),"timing fiber park");
    }
    check(arg==stop,"benchmark stop");
    f.terminal=true;uint32_t ignored=0;
    checked(sceFiberReturnToThread(stop,&ignored),"benchmark final park");
    fail("resumed timing terminal",-1);
}
template<class F> void timing(const char* label,F call){
    unsigned count=0;
    auto round=[&](){++count;uint32_t v=call(count);check(v==payload(count),"timing reply");};
    for(unsigned i=0;i<warm;++i)round();
    std::array<uint64_t,batches> samples{};
    for(unsigned b=0;b<batches;++b){auto begin=now();
        for(unsigned i=0;i<perBatch;++i)round();
        samples[b]=now()-begin;
    }
    check(count==total,"timing count");
    for(unsigned b=0;b<batches;++b)note("batch %s i=%u trips=%u elapsedUs=%llu",label,b,perBatch,(unsigned long long)samples[b]);
    std::sort(samples.begin(),samples.end());
    note("Q06 %s warmTrips=%u measuredTrips=%u oneWayHandoffs=%u batch=%u medianBatchUs=%llu p95BatchUs=%llu",label,warm,count-warm,2*(count-warm),perBatch,
         (unsigned long long)samples[batches/2],(unsigned long long)samples[(95*batches+99)/100-1]);
}
int qualify(SceSize,void*){
    carrier=sceKernelGetThreadId();tlsMarker=0x63;carrierTlsAddress=&tlsMarker;int core=sceKernelGetCpuId();
    int mask=sceKernelGetThreadCpuAffinityMask(carrier);
    note("platform gcc=%s tid=%x cpuId=%d requestedMask=%x effectiveMask=%x priority=%x stackPerFiber=%u sharedCarrierTLS marker=%u r9=excluded",__VERSION__,carrier,core,SCE_KERNEL_CPU_MASK_USER_0,mask,sceKernelGetThreadCurrentPriority(),stackBytes,tlsMarker);
    check(mask==SCE_KERNEL_CPU_MASK_USER_0,"carrier affinity");
    phase=1;clocks("start");memory("initial");int rc=sceSysmoduleLoadModule(SCE_SYSMODULE_FIBER);
    note("load module rc=%08x",unsigned(rc));checked(rc,"load fiber module");
    auto allocate=[](unsigned){return static_cast<uint8_t*>(memalign(128,stackBytes+2*guard));};
    bool reachedSecond=false;
    auto inject=[&](unsigned i)->uint8_t*{if(i==1){reachedSecond=true;return nullptr;}return allocate(i);};
    check(!reservePair(fibers,inject,free) && reachedSecond && !fibers[0].alloc && !fibers[1].alloc,"allocation rollback preflight");
    check(reservePair(fibers,allocate,free),"reserve stable stacks");
    note("two stacks reserved; second-allocation injected failure rollback passed");
    memory("reserved");go=makeSem("r04-go");ack=makeSem("r04-ack");
    phase=2;Device backend;
    for(unsigned cycle=0;cycle<3;++cycle){
        unsigned completed=0;check(exercise(backend,completed),"policy oracle");
        note("Q02-Q05 cycle=%u completed=%u external=%u ABI GPR/D registers, nested stack, explicit FP/TLS, unwind and finalization passed",cycle,completed,eventCount.load());
    }
    phase=3;
    std::array<uint64_t,101> overhead{};
    for(auto& d:overhead){auto start=now();d=now()-start;}std::sort(overhead.begin(),overhead.end());
    note("timer back-to-back median/p95 us=%llu/%llu",(unsigned long long)overhead[50],(unsigned long long)overhead[95]);
    auto semStart=clocks("semaphore start");auto peer=worker("r04-ping",pingPeer,SCE_KERNEL_CPU_MASK_USER_0);
    timing("semaphore",[](uint32_t arg){sent=arg;post(go);waitSem(ack);return received.load();});
    join(peer);check(peerRounds==total && peerCpu==core && peerMask==mask,"peer count or placement");
    note("peer cpuId=%d effectiveMask=%x roundCount=%u",peerCpu,peerMask,peerRounds);
    phase=4;auto fiberStart=clocks("fiber start");Fiber& f=fibers[0];f.init(0,timingEntry);
    timing("fiber",[&](uint32_t arg){uint32_t result=0;checked(sceFiberRun(&f.obj,arg,&result),"benchmark run");return result;});
    uint32_t ended=0;checked(sceFiberRun(&f.obj,stop,&ended),"benchmark terminate");
    check(fiberRounds==total && ended==stop && f.terminal && f.guards(),"benchmark completion");
    f.release();auto end=clocks("end");
    bool comparable=semStart==fiberStart && fiberStart==end && *std::min_element(end.begin(),end.end())>0;
    note("Q06 comparableClockSamples=%u (API samples only); integrated runtime and external clock settings unmeasured",unsigned(comparable));
    for(auto& slot:fibers){check(!slot.live && slot.guards(),"storage retirement");free(slot.alloc);slot.alloc=nullptr;}
    checked(sceKernelDeleteSema(go),"delete go");checked(sceKernelDeleteSema(ack),"delete ack");
    rc=sceSysmoduleUnloadModule(SCE_SYSMODULE_FIBER);note("module unload rc=%08x",unsigned(rc));checked(rc,"unload module");
    memory("final");phase=5;note("PASS standalone qualification; physical retest/review required before any runtime adoption");
    return 0;
}
}

int main(){
    sceIoMkdir("ux0:data/REOFIB001",0777);
    auto epoch=static_cast<long long>(time(nullptr));
    snprintf(runPath,sizeof runPath,"ux0:data/REOFIB001/probe-%lld-%llu.txt",epoch,(unsigned long long)now());
    logFile=fopen(runPath,"w");if(!logFile)return 1;
    note("R04-PROBE 01.00 base=6656a2d0bb54938422e54b8f8a1a4191e640ab18 run=%lld log=%s; supervisor deadline=45s",epoch,runPath);
    SceUID id=worker("r04-carrier",qualify,SCE_KERNEL_CPU_MASK_USER_0);
    SceUInt limit=45000000;int status=-1;
    int rc=sceKernelWaitThreadEnd(id,&status,&limit);
    if(rc<0){
        // Separate file avoids contending on a stream or lock owned by a stuck carrier.
        char path[168];snprintf(path,sizeof path,"%s.supervisor",runPath);
        if(FILE* emergency=fopen(path,"w")){fprintf(emergency,"FAIL carrier wait rc=%08x phase=%u checkpoint=%u\n",unsigned(rc),phase.load(),checkpoint.load());fclose(emergency);}
        sceKernelExitProcess(2);return 2;
    }
    checked(sceKernelDeleteThread(id),"delete carrier");fclose(logFile);return status;
}
