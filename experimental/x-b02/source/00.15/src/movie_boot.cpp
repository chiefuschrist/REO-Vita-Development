#include "movie_boot.h"
#include "perf.h"
#include "Common.h"
#include "retail_boot_trace.h"
#include "o0_functions.h"
#include "o1_functions.h"
#include "o2_functions.h"
#include <cstdarg>
#include <chrono>
#include <cstring>
#include <cstdio>

void xbScenarioTick();
void xbGameplayTick();
void xbSimulationStep();
void xbPadGuestRead(uint16_t activeLow);
bool xbFastBoot(){static const bool on=xbFlag("fast-boot");return on;}
namespace {
bool skipOpening(){static const bool on=xbFlag("skip-intro-movie");return on;}
bool autoTitle(){static const bool on=xbFlag("auto-title-start");return on;}
std::atomic<bool> openingComplete{},titleAnswered{};
constexpr unsigned frontSlot=0x5b7d00;
std::atomic<unsigned> openingOwner{}, frontend{~0u}, ticks{}, inputSent{}, finished{};
std::atomic<unsigned> timer{}, skipLatch{}, player{}, playback{}, clockNum{}, clockDen{}, clockValid{}, decoderState{};
void logMovie(const char* format,...){
    char line[320];
    va_list args;va_start(args,format);vsnprintf(line,sizeof line,format,args);va_end(args);
    reoRetailMark(line);
}
bool mainSpan(uint32_t p,unsigned n){
    auto bank=p&0xfe000000u;
    return (bank==0 || bank==0x20000000 || bank==0x80000000 || bank==0xa0000000) &&
           (p&0x1ffffffu)!=0 && (p&3)==0 && (p&0x1ffffffu)<=0x2000000u-n;
}
template<unsigned pc> struct Call {
    static inline PS2Runtime::RecompiledFunction previous;
    static inline std::atomic<unsigned> entered{},returned{},lastResult{};
};
void snapshot(uint8_t* rdram,R5900Context* ctx,PS2Runtime* runtime,unsigned p){
    unsigned state=READ32(p)&0xffffff, old=frontend.exchange(state);
    timer=READ16(p+8);skipLatch=READ32(p+0x5c);
    auto work=READ32(0x303688);
    player=mainSpan(work,0x84)?READ32(work):0;
    playback=mainSpan(work,0x84)?READ8(work+0x80):~0u;
    auto dec=READ32(0x23f624);
    if(mainSpan(dec,0xf10)){
        clockNum=READ32(dec+0xf08);clockDen=READ32(dec+0xf0c);
        decoderState=READ32(dec+0x48);clockValid=1;
    }else clockValid=0;
    static unsigned logged=0; // owner of this frontend task
    if(old!=state && logged<64){
        ++logged;
        logMovie("MOVIE frontend task=0058d260 ctx=%08x state=%06x timer=%u latch=%u player=%08x playerStatus=%d",p,state,timer.load(),skipLatch.load(),player.load(),int(playback.load()));
    }
    static unsigned lastHeld=~0u,lastEdge=~0u,lastCursor=~0u,padLogs=0;
    unsigned held=READ32(0x300888),edge=READ32(0x300880),cursor=READ8(p+0xc);
    if(padLogs<96 && (held!=lastHeld || edge!=lastEdge || cursor!=lastCursor)){
        ++padLogs;
        logMovie("PAD frontend state=%06x held=%08x edge=%08x repeat=%08x cursor=%u",state,held,edge,READ32(0x300898),cursor);
    }
    lastHeld=held;lastEdge=edge;lastCursor=cursor;
    if(state==0x030100 || (state&0xffff)==0x0501) finished=1;
}
// These inclusive wall times measure one synchronous host activation. An EE
// yield ends the activation and later guest work is counted at its own entry.
struct FrontendWall {
    using Clock=std::chrono::steady_clock;
    std::atomic<uint64_t> calls{},us{};
};
FrontendWall frontendWall[5];
bool timeFrontend(){static const bool enabled=xbFlag("perf-mode");return enabled;}
template<unsigned pc> struct FrontendTimer {
    static constexpr int slot=pc==0x1c4758?0:pc==0x396fe0?1:pc==0x58d470?2:pc==0x59ca90?3:pc==0x6190c0?4:-1;
    FrontendWall::Clock::time_point start{};
    FrontendTimer(){if constexpr(slot>=0)if(timeFrontend())start=FrontendWall::Clock::now();}
    ~FrontendTimer(){
        if constexpr(slot>=0)if(start!=FrontendWall::Clock::time_point{}){
            auto us=std::chrono::duration_cast<std::chrono::microseconds>(FrontendWall::Clock::now()-start).count();
            frontendWall[slot].calls.fetch_add(1,std::memory_order_relaxed);
            frontendWall[slot].us.fetch_add(us,std::memory_order_relaxed);
        }
    }
};
template<unsigned pc>
void movieCall(uint8_t* rdram,R5900Context* ctx,PS2Runtime* runtime){
    using C=Call<pc>;
    const auto ra=GPR_U32(ctx,31), a0=GPR_U32(ctx,4);
    if(ctx->pc!=pc){C::previous(rdram,ctx,runtime);return;}
    FrontendTimer<pc> phaseTimer;
    auto n=++C::entered;
    const auto a1=GPR_U32(ctx,5);
    const bool portZeroRead=pc==0x12b0d8 && ra==0x1e8a84 && GPR_U32(ctx,21)==0 && a0==READ8(0x33d056);
    if constexpr(pc==0x599670){
        if(ra==0x599d34 && mainSpan(a0,0x228) && a0==READ32(frontSlot) &&
           (READ32(a0)&0xffffff)==0x030100 && !READ32(a0+0x5c)){
            unsigned edge=READ16(a0+0x52);
            bool inject=!(edge&0x8000) && autoTitle() && openingComplete.load() &&
                        a0==openingOwner.load() && !titleAnswered.load();
            if(inject) WRITE16(a0+0x52,edge|0x8000);
            C::previous(rdram,ctx,runtime);
            if(inject) WRITE16(a0+0x52,edge);
            ++C::returned;C::lastResult=GPR_U32(ctx,2);
            if(GPR_U32(ctx,2)==1 && !titleAnswered.exchange(true))
                logMovie("PAD title accepted source=%s ra=%08x edge=%04x restored=%04x latch=%u",
                         inject?"auto-title":"guest",ra,edge,READ16(a0+0x52),READ32(a0+0x5c));
            return;
        }
    }
    if constexpr(pc==0x619d30){if(ra==0x619a0c)xbSimulationStep();}
    if constexpr(pc==0x619bb0){if(ra==0x6199e4)xbGameplayTick();}
    if constexpr(pc==0x6191b0){if(ra==0x619110)xbScenarioTick();}
    if constexpr(pc==0x6190c0){
        if(n==1) logMovie("PAD offline scenario task entered overlay=2 pc=006190c0 ra=%08x task=%08x",ra,a0);
    }
    if constexpr(pc==0x59ca90){
        unsigned sel=READ32(0x5b7d30);
        if(mainSpan(sel,0x268)){
            static unsigned prev=~0u,last=~0u,logs=0;
            unsigned stage=READ16(sel+8), edge=READ32(0x300790);
            if((stage!=prev || edge!=last) && logs<80){
                ++logs;logMovie("PAD single play pc=0059ca90 stage/sub=%04x held=%08x edge=%08x scenario/actor=%u/%u",stage,READ32(0x300798),edge,READ8(0x2f51c6),READ8(0x2f51c8));
            }
            prev=stage;last=edge;
        }
    }
    if constexpr(pc==0x58d260){
        ++ticks;
        auto p=READ32(frontSlot);
        if(mainSpan(p,0x228))snapshot(rdram,ctx,runtime,p);
    }
    if constexpr(pc==0x59a280){
        if(ra==0x58d3e4 && a0==READ32(frontSlot) && mainSpan(a0,0x228) &&
           (READ32(a0)&0xffffff)==0 && !finished.load() && !openingOwner.load())
            openingOwner=a0;
    }
    if constexpr(pc==0x599670){
        // This leaf consumes the local frontend edge copy and cannot yield.
        // Restore it before the caller or any other UI consumer runs.
        if(skipOpening() && !finished.load() && !inputSent.load() && ra==0x59a410 &&
           a0==openingOwner.load() && mainSpan(a0,0x228) && a0==READ32(frontSlot) &&
           (READ32(a0)&0xffffff)==0x020000 && READ32(a0+0x5c)==0){
            unsigned edge=READ16(a0+0x52);
            if(!(edge&0x8000)){
                inputSent=1;
                WRITE16(a0+0x52,edge|0x8000);
                C::previous(rdram,ctx,runtime);
                WRITE16(a0+0x52,edge);
                ++C::returned;C::lastResult=GPR_U32(ctx,2);
                logMovie("MOVIE opening Start consumed pc=00599670 caller=0059a408 ctx=%08x resumed=%08x v0=%u latch=%u edgeRestored=%04x",a0,ctx->pc,GPR_U32(ctx,2),READ32(a0+0x5c),READ16(a0+0x52));
                return;
            }
        }
    }
    if(n<=2)logMovie("MOVIE enter pc=%08x ra=%08x tid=%d a0=%08x a1=%08x a2=%08x",pc,ra,g_currentThreadId,a0,GPR_U32(ctx,5),GPR_U32(ctx,6));
    C::previous(rdram,ctx,runtime);
    if(ctx->pc!=ra)return;
    ++C::returned;C::lastResult=GPR_U32(ctx,2);
    if(n<=2)logMovie("MOVIE return pc=%08x ra=%08x v0=%08x",pc,ra,GPR_U32(ctx,2));
    if constexpr(pc==0x12b0d8){
        if(portZeroRead && GPR_U32(ctx,2)==18 && mainSpan(a1,18)) xbPadGuestRead(READ16(a1));
    }
    if constexpr(pc==0x12b280){
        static std::atomic<unsigned> last{~0u},logs{};
        auto v=GPR_U32(ctx,2);
        if(ra==0x1e859c && GPR_U32(ctx,21)==0 && last.exchange(v)!=v && ++logs<=12)
            logMovie("PAD libpad2 state pc=0012b280 socket=%u stable=%u",a0,v);
    }
    if constexpr(pc==0x599600){
        if((ra==0x59a470 || ra==0x59a4e8) && a0==openingOwner.load() &&
           mainSpan(a0,0x228) && a0==READ32(frontSlot) && (READ32(a0)&0xffffff)==0x100 &&
           !READ32(a0+0x5c)) openingComplete=true;
        if(a0==openingOwner.load() && mainSpan(a0,0x228) && !finished.exchange(1))
            logMovie("MOVIE opening completed via 00599600 ra=%08x nextState=%06x latch=%u",ra,READ32(a0)&0xffffff,READ32(a0+0x5c));
    }
    if constexpr(pc==0x396fe0){
        if((ra==0x599e98 || ra==0x398018) && n<=12){
            auto work=READ32(0x303688);
            logMovie("MOVIE retail release returned pc=00396fe0 ra=%08x work=%08x ownerAfter=%08x",ra,work,mainSpan(work,4)?READ32(work):~0u);
        }
    }
}
template<unsigned pc>
void base(PS2Runtime& rt){
    if(!rt.hasFunction(pc))throw std::runtime_error("missing retail movie function "+std::to_string(pc));
    Call<pc>::previous=rt.lookupFunction(pc);
    rt.registerFunction(pc,movieCall<pc>);
}
template<unsigned pc>
void overlay(PS2Runtime& rt,PS2Runtime::RecompiledFunction generated){
    // Overlay identity and symbol match the shipped o0/o1 registration TUs.
    constexpr bool front=pc>=0x58d000;
    Call<pc>::previous=generated;
    rt.registerOverlayFunction(front?0x58d000:0x38c400,0x336f574d,4,(pc==0x6190c0 || pc==0x6191b0 || pc==0x619bb0 || pc==0x619d30)?3:front?2:1,pc,movieCall<pc>);
}
}
extern void xbInstallWalks(PS2Runtime&);
void xbInstallMovieBoot(PS2Runtime& rt){
    xbInstallWalks(rt);
    overlay<0x58d260>(rt,o1_0058D260_0x58d260);
    overlay<0x59a280>(rt,o1_0059A280_0x59a280);
    overlay<0x599670>(rt,o1_00599670_0x599670);
    overlay<0x599e70>(rt,o1_00599E70_0x599e70);
    overlay<0x599600>(rt,o1_00599600_0x599600);
    overlay<0x599b80>(rt,o1_00599B80_0x599b80);
    overlay<0x58d470>(rt,o1_0058D470_0x58d470);
    overlay<0x397e90>(rt,o0_00397E90_0x397e90);
    overlay<0x3974a0>(rt,o0_003974A0_0x3974a0);
    overlay<0x396fe0>(rt,o0_00396FE0_0x396fe0);
    overlay<0x397500>(rt,o0_00397500_0x397500);
    overlay<0x599f20>(rt,o1_00599F20_0x599f20);
    overlay<0x397f70>(rt,o0_00397F70_0x397f70);
    overlay<0x58daa0>(rt,o1_0058DAA0_0x58daa0);
    overlay<0x59b170>(rt,o1_0059B170_0x59b170);
    overlay<0x59ca90>(rt,o1_0059CA90_0x59ca90);
    overlay<0x59d130>(rt,o1_0059D130_0x59d130);
    overlay<0x59dff0>(rt,o1_0059DFF0_0x59dff0);
    overlay<0x5a0620>(rt,o1_005A0620_0x5a0620);
    overlay<0x5a1b00>(rt,o1_005A1B00_0x5a1b00);
    overlay<0x5a27a0>(rt,o1_005A27A0_0x5a27a0);
    overlay<0x5a2ce0>(rt,o1_005A2CE0_0x5a2ce0);
    overlay<0x5a33c0>(rt,o1_005A33C0_0x5a33c0);
    overlay<0x59d050>(rt,o1_0059D050_0x59d050);
    overlay<0x58db60>(rt,o1_0058DB60_0x58db60);
    overlay<0x619d30>(rt,o2_00619D30_0x619d30);
    overlay<0x619bb0>(rt,o2_00619BB0_0x619bb0);
    overlay<0x6191b0>(rt,o2_006191B0_0x6191b0);
    overlay<0x6190c0>(rt,o2_006190C0_0x6190c0);
    base<0x12b0d8>(rt);base<0x12b280>(rt);base<0x143980>(rt);
    base<0x1c4758>(rt);base<0x1c4dd0>(rt);base<0x128210>(rt);base<0x128258>(rt);base<0x1c5590>(rt);
    logMovie("MOVIE resolved skip-intro-movie=%u fast-boot=%u; retail CPU movie route",unsigned(skipOpening()),unsigned(xbFastBoot()));
}
void xbMovieReport(){
    if(!ticks.load() && !Call<0x1c4758>::entered.load())return;
    logMovie("MOVIE ticks=%u front=%06x timer=%u latch=%u injected=%u player=%08x status=%d clockValid=%u rawF08/F0C=%u/%u dec48=%08x",
        ticks.load(),frontend.load(),timer.load(),skipLatch.load(),inputSent.load(),player.load(),int(playback.load()),clockValid.load(),clockNum.load(),clockDen.load(),decoderState.load());
    if(timeFrontend()){
        char summary[384]="FRONT inclusive calls/us ringInit1c4758 release396fe0 menu58d470 single59ca90 scenario6190c0";
        size_t used=std::strlen(summary);
        for(const auto& phase:frontendWall)
            used+=std::snprintf(summary+used,sizeof(summary)-used," %llu/%llu",(unsigned long long)phase.calls.load(),(unsigned long long)phase.us.load());
        reoRetailMark(summary);
    }
    // Counts are entries / synchronous returns to saved RA. Resumes inside a
    // generated function can complete without revisiting the entry wrapper.
    logMovie("MOVIE enter/returned ringInit=%u/%u feed=%u/%u picture=%u/%u picture2=%u/%u endProgram=%u/%u release=%u/%u busyLast=%u",
        Call<0x1c4758>::entered.load(),Call<0x1c4758>::returned.load(),Call<0x1c4dd0>::entered.load(),Call<0x1c4dd0>::returned.load(),
        Call<0x128210>::entered.load(),Call<0x128210>::returned.load(),Call<0x128258>::entered.load(),Call<0x128258>::returned.load(),
        Call<0x1c5590>::entered.load(),Call<0x1c5590>::returned.load(),Call<0x396fe0>::entered.load(),Call<0x396fe0>::returned.load(),Call<0x397500>::lastResult.load());
}
