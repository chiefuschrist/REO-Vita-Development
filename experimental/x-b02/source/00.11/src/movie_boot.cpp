#include "movie_boot.h"
#include "perf.h"
#include "Common.h"
#include "retail_boot_trace.h"
#include "o0_functions.h"
#include "o1_functions.h"
#include <cstdarg>

bool xbFastBoot(){static const bool on=xbFlag("fast-boot");return on;}
namespace {
bool skipOpening(){static const bool on=xbFlag("skip-intro-movie");return on;}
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
    if(state==0x030100 || (state&0xffff)==0x0501) finished=1;
}
template<unsigned pc>
void movieCall(uint8_t* rdram,R5900Context* ctx,PS2Runtime* runtime){
    using C=Call<pc>;
    const auto ra=GPR_U32(ctx,31), a0=GPR_U32(ctx,4);
    if(ctx->pc!=pc){C::previous(rdram,ctx,runtime);return;}
    auto n=++C::entered;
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
    if constexpr(pc==0x599600){
        if(a0==openingOwner.load() && mainSpan(a0,0x228) && !finished.exchange(1))
            logMovie("MOVIE opening completed via 00599600 ra=%08x nextState=%06x latch=%u",ra,READ32(a0)&0xffffff,READ32(a0+0x5c));
    }
    if constexpr(pc==0x396fe0){
        if(ra==0x599e98 && n<=8){
            auto work=READ32(0x303688);
            logMovie("MOVIE retail release returned pc=00396fe0 work=%08x ownerAfter=%08x",work,mainSpan(work,4)?READ32(work):~0u);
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
    rt.registerOverlayFunction(front?0x58d000:0x38c400,0x336f574d,4,front?2:1,pc,movieCall<pc>);
}
}
void xbInstallMovieBoot(PS2Runtime& rt){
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
    base<0x1c4758>(rt);base<0x1c4dd0>(rt);base<0x128210>(rt);base<0x128258>(rt);base<0x1c5590>(rt);
    logMovie("MOVIE resolved skip-intro-movie=%u fast-boot=%u; retail CPU movie route",unsigned(skipOpening()),unsigned(xbFastBoot()));
}
void xbMovieReport(){
    if(!ticks.load() && !Call<0x1c4758>::entered.load())return;
    logMovie("MOVIE ticks=%u front=%06x timer=%u latch=%u injected=%u player=%08x status=%d clockValid=%u rawF08/F0C=%u/%u dec48=%08x",
        ticks.load(),frontend.load(),timer.load(),skipLatch.load(),inputSent.load(),player.load(),int(playback.load()),clockValid.load(),clockNum.load(),clockDen.load(),decoderState.load());
    // Counts are entries / synchronous returns to saved RA. Resumes inside a
    // generated function can complete without revisiting the entry wrapper.
    logMovie("MOVIE enter/returned ringInit=%u/%u feed=%u/%u picture=%u/%u picture2=%u/%u endProgram=%u/%u release=%u/%u busyLast=%u",
        Call<0x1c4758>::entered.load(),Call<0x1c4758>::returned.load(),Call<0x1c4dd0>::entered.load(),Call<0x1c4dd0>::returned.load(),
        Call<0x128210>::entered.load(),Call<0x128210>::returned.load(),Call<0x128258>::entered.load(),Call<0x128258>::returned.load(),
        Call<0x1c5590>::entered.load(),Call<0x1c5590>::returned.load(),Call<0x396fe0>::entered.load(),Call<0x396fe0>::returned.load(),Call<0x397500>::lastResult.load());
}
