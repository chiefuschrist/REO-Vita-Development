#include "card_boot.h"
#include "movie_boot.h"
#include "perf.h"
#include "Common.h"
#include "retail_boot_trace.h"
#include <cstdarg>

bool xbNoSaveBoot() {
    static const bool enabled = xbFlag("no-save-boot");
    return enabled;
}

namespace {
constexpr uint32_t contextSlot=0x303680, command=0x3032dc, result=0x303234;
constexpr unsigned unseen=~0u;
std::atomic<bool> armed{}, consumed{};
std::atomic<unsigned> bootTicks{}, cardTicks{}, polls{}, openAttempts{}, iconPolls{}, scans{}, workers{};
std::atomic<unsigned> stage{unseen}, uiState{unseen}, input{}, nextState{unseen};
std::atomic<unsigned> backend{}, substep{}, reply{}, iconStatus{unseen}, bootDelay{}, dialog{};
std::atomic<unsigned> phaseMessages{}, stageMessages{}, keyMessages{}, nextMessages{}, iconMessages{}, workerMessages{}, scanMessages{};
std::atomic<int> group2{},group4{};
std::atomic<unsigned> iconIoMessages{}, handoffs{};
bool valid(uint32_t p) { return p && p<=0x02000000-0xfc && !(p&3); }

void mark(const char* fmt,...) {
    char buf[320];
    va_list args;
    va_start(args,fmt);
    vsnprintf(buf,sizeof(buf),fmt,args);
    va_end(args);
    reoRetailMark(buf);
}
bool permit(std::atomic<unsigned>& n,unsigned limit) {
    return n.load(std::memory_order_relaxed)<limit && n.fetch_add(1,std::memory_order_relaxed)<limit;
}
template<unsigned pc> PS2Runtime::RecompiledFunction original=nullptr;

template<unsigned pc>
void hook(uint8_t* rdram,R5900Context* ctx,PS2Runtime* runtime) {
    const uint32_t ra=GPR_U32(ctx,31), a0=GPR_U32(ctx,4);
    if(ctx->pc!=pc) { original<pc>(rdram,ctx,runtime); return; }

    if constexpr(pc==0x1483c0) {
        if(valid(a0)) {
            ++bootTicks;
            unsigned s=READ8(a0+9);
            unsigned prior=stage.exchange(s);
            bootDelay=READ8(a0+10);
            if(xbFastBoot() && xbShortenSplash(prior,s,bootDelay.load())) {
                mark("FAST boot stage=%u dispatch=%08x countdown=128 -> 21",s,xbSplashPc(s));
                WRITE8(a0+10,21);
            }
            if(prior!=s && permit(stageMessages,32))
                mark("BOOT STATE 001483c0 tid=%d stage=%u countdown=%u",g_currentThreadId,s,bootDelay.load());
        }
    }
    if constexpr(pc==0x14ec60) {
        bool initial=ra==0x1484e0 && a0==0 && GPR_U32(ctx,5)==0;
        armed.store(initial && !consumed.load());
        if(permit(scanMessages,20))
            mark("MC init 0014ec60 ra=%08x args=%u/%u initial=%u",ra,a0,GPR_U32(ctx,5),unsigned(initial));
    }
    if constexpr(pc==0x14f100) {
        auto p=READ32(contextSlot);
        if(valid(p)) {
            ++cardTicks;
            unsigned root=READ8(p+1), phase=READ8(p+2), msg=READ32(p+0x2c);
            unsigned state=(root<<8)|phase;
            unsigned keys=READ32(0x300790)&0xffff;
            if(input.exchange(keys)!=keys && keys && permit(keyMessages,12))
                mark("MC guest input edge=%04x stage=%u root=%u phase=%u",keys,stage.load(),root,phase);
            unsigned lastMsg=dialog.exchange(msg);
            backend=READ32(command);substep=READ32(0x303210);reply=READ32(result);
            if((uiState.exchange(state)!=state || lastMsg!=msg) && permit(phaseMessages,40))
                mark("MC UI 0014f100 ctx=%08x root=%u phase=%u msg=%u timer=%u cmd=%u step=%u result=%d",p,root,phase,msg,READ32(p+0x10),backend.load(),substep.load(),int(reply.load()));
        }
    }
    if constexpr(pc==0x153d20) {
        if(ra==0x14f368 && permit(scanMessages,20))
            mark("MC icon 00153d20 enter ctx=%08x dest=%08x filenameVA=%08x",a0,GPR_U32(ctx,5),GPR_U32(ctx,6));
    }
    if constexpr(pc==0x183cc8) { if(ra==0x153d50) ++openAttempts; }
    if constexpr(pc==0x184948) { if(ra==0x153d80) ++iconPolls; }
    if constexpr(pc==0x1843a0) {
        if(ra==0x153d78 && permit(iconIoMessages,12))
            mark("MC icon read 001843a0 handle=%08x sectors=%u dest=%08x",a0,GPR_U32(ctx,5),GPR_U32(ctx,6));
    }
    if constexpr(pc==0x146470) {
        if(ra==0x1487c4 && permit(handoffs,4))
            mark("BOOT stage 12 handoff 001487bc -> 00146470 latch=%u",READ32(0x300a68));
    }
    if constexpr(pc==0x14c340) {
        ++scans;
        auto p=GPR_U32(ctx,16);
        bool initial=ra==0x14f644 && armed.load() && valid(p) && p==READ32(contextSlot)
            && READ8(p+1)==1 && READ8(p+2)==1 && READ32(p+0x2c)==8
            && READ32(p+0x1c)==0 && READ32(p+0x20)==0 && READ32(command)==0
            && a0==READ32(p+0x24) && GPR_U32(ctx,5)==READ32(p+0xec) && GPR_U32(ctx,6)==1;
        if(xbNoSaveBoot() && initial && !consumed.exchange(true)) {
            armed=false;
            WRITE32(result, uint32_t(-254));
            SET_GPR_S32(ctx,2,-254);
            ctx->pc=ra;
            mark("MC no-save 0014c340 ra=%08x ctx=%08x cmd=0 [00303234]=-254 v0=-254; scan unsubmitted",ra,p);
            return;
        }
        if(permit(scanMessages,20)) mark("MC retail scan 0014c340 ra=%08x ctx=%08x cmd=%u match=%u",ra,p,READ32(command),unsigned(initial));
    }
    if constexpr(pc==0x185cd8) {
        if(ra==0x185934 || ra==0x185a10) {
            auto& tid=ra==0x185934 ? group2 : group4;
            int empty=0;
            if(!tid.load(std::memory_order_relaxed) && tid.compare_exchange_strong(empty,g_currentThreadId))
                mark("CRI sleep group=%u tid=%d ra=%08x syscall=00114544",ra==0x185934?2:4,g_currentThreadId,ra);
        }
    }
    if constexpr(pc==0x15cd70) {
        unsigned s=READ8(0x3052a8);
        if(nextState.exchange(s)!=s && permit(nextMessages,24))
            mark("BOOT later dispatcher 0015cd70 state=%u ra=%08x",s,ra);
    }
    original<pc>(rdram,ctx,runtime);
    if(ctx->pc!=ra) return;  // A yielded guest call has no final result yet.
    unsigned v=GPR_U32(ctx,2);
    if constexpr(pc==0x183cc8 || pc==0x1843a0 || pc==0x183f50) {
        if(((pc==0x183cc8 && ra==0x153d50 && v) || (pc==0x1843a0 && ra==0x153d78) ||
            (pc==0x183f50 && ra==0x153d9c)) && permit(iconIoMessages,12))
            mark("MC icon fn=%08x returned ra=%08x v0=%08x",pc,ra,v);
    }
    if constexpr(pc==0x153d20) {
        if(ra==0x14f368 && valid(a0) && permit(scanMessages,20))
            mark("MC icon 00153d20 returned ready=%u manifest=%08x",READ32(a0+0x40),READ32(a0+0x28));
    }
    if constexpr(pc==0x184948) {
        if(ra==0x153d80 && iconStatus.exchange(v)!=v && permit(iconMessages,16))
            mark("MC icon 00184948 handle=%08x status=%d expected=3",a0,int(v));
    }
    if constexpr(pc==0x14cf30) {
        if(ra==0x14f64c) {
            static std::atomic<unsigned> lastPoll{}, changes{};
            unsigned n=++polls;
            reply=v;
            unsigned old=lastPoll.exchange(v);
            if((n==1 || old!=v) && permit(changes,16))
                mark("MC poll 0014cf30 ra=%08x v0=%d cmd=%u step=%u",ra,int(v),READ32(command),READ32(0x303210));
        }
    }
    if constexpr(pc==0x14f100) {
        if(ra==0x1484f4 && v==0 && permit(scanMessages,20))
            mark("MC UI returned 0 to 001484f4; retail boot can advance");
    }
    if constexpr(pc==0x12e118 || pc==0x12ff88 || pc==0x131148) {
        ++workers;
        if(permit(workerMessages,24))
            mark("MC libmc2 worker=%08x tid=%d ra=%08x port=%u v0=%08x request=%u",pc,g_currentThreadId,ra,a0,v,READ32(0x275084));
    }
}
template<unsigned pc>
void bind(PS2Runtime& rt) {
    if(!rt.hasFunction(pc)) throw std::runtime_error("missing 00.11 retail card hook "+std::to_string(pc));
    original<pc> = rt.lookupFunction(pc);
    rt.registerFunction(pc,hook<pc>);
}
}
void xbInstallCardBoot(PS2Runtime& rt) {
    bind<0x1483c0>(rt); bind<0x14ec60>(rt); bind<0x14f100>(rt);
    bind<0x153d20>(rt); bind<0x183cc8>(rt); bind<0x184948>(rt);
    bind<0x1843a0>(rt); bind<0x183f50>(rt); bind<0x146470>(rt);
    bind<0x14c340>(rt); bind<0x14cf30>(rt); bind<0x185cd8>(rt);
    bind<0x12e118>(rt); bind<0x12ff88>(rt); bind<0x131148>(rt); bind<0x15cd70>(rt);
    xbInstallMovieBoot(rt);
    mark("MC boot mode=%s hooks installed after File2Workers",xbNoSaveBoot()?"no-save one-shot; both card slots absent":"retail");
}
void xbCardReport() {
    mark("MC samples bootTicks=%u stage=%d delay=%u cardTicks=%u rootPhase=%04x msg=%u cmd=%u step=%u result=%d opens=%u iconPolls=%u iconStatus=%d scanStarts=%u polls=%u mcWorkers=%u applied=%u later=%d",
        bootTicks.load(),int(stage.load()),bootDelay.load(),cardTicks.load(),uiState.load(),dialog.load(),backend.load(),substep.load(),int(reply.load()),openAttempts.load(),iconPolls.load(),int(iconStatus.load()),scans.load(),polls.load(),workers.load(),unsigned(consumed.load()),int(nextState.load()));
}
