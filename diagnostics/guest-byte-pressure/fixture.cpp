// SPDX-License-Identifier: GPL-3.0-only
// Modified 2026-12-05 from the REO 1.0.21-rc1 guest pacing fixture.
// Exercises byte-pressure control, release, and cancellation. See NOTICE.md.
// Characterization of the existing hard byte wait, NOT a deadlock fix.
#include "ps2_runtime.h"
#include "ps2_runtime_macros.h"
#include "ps2_syscalls.h"
#include "runtime/ps2_gs_gpu.h"
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <thread>
#include <vector>
void pacingCheckpoint(const char*, ...);
void memoryCheckpoint(const char*, unsigned);
void ps2GsSetDispatchTestGate(bool);
bool ps2GsDispatchTestGateWaiting() noexcept;
uint32_t ps2IoRegLockDepth() noexcept;
uint32_t ps2ActualGuestExecutionDepth(PS2Runtime*) noexcept;
void reoByteSetup(unsigned);
void reoByteSnapshot(unsigned*,unsigned*,unsigned*,int*,unsigned*);
bool reoByteOrdinary();
namespace {
using Clock=std::chrono::steady_clock;
constexpr unsigned Packet=256u*1024u, Cap=4u*1024u*1024u;
constexpr uint32_t Entry=0x10000, Observer=0x10200, Irq=0x10300;
std::atomic<unsigned> failures{0}, checks{0}, irqCalls{0}, observerCalls{0}, ioDepth{0}, guestDepth{0};
std::atomic<bool> callbackEntered{false}, callbackReturned{false}, storeReturned{false}, afterStop{false};
void check(bool ok,const char* s){++checks;if(!ok)++failures;pacingCheckpoint("%s %s\n",ok?"PASS":"FAIL",s);}
struct State { unsigned bytes, waits, depth; int tid; unsigned completed; };
State snapshot(){State s{};reoByteSnapshot(&s.bytes,&s.waits,&s.depth,&s.tid,&s.completed);return s;}
template<class F> bool waitFor(F f,int ms=5000){auto end=Clock::now()+std::chrono::milliseconds(ms);while(!f() && Clock::now()<end)std::this_thread::sleep_for(std::chrono::milliseconds(1));return f();}
// Valid PACKED GIF data, same test format as 00.16; the final DMA packet is guest RAM backed.
void fillPacket(uint8_t* p,unsigned frame){std::memset(p,0,Packet);uint64_t tag[6]={(1ull<<60)|1u,0xeu,frame,0x4cu,(1ull<<60)|0x8000u|(Packet/16u-3u),0xfu};std::memcpy(p,tag,sizeof(tag));}
void dma(uint32_t channel,uint32_t,uint32_t,uint32_t,const uint8_t*,void* user){
    if(channel!=0x1000A000)return;
    auto* rt=static_cast<PS2Runtime*>(user);
    ioDepth=ps2IoRegLockDepth();guestDepth=ps2ActualGuestExecutionDepth(rt);callbackEntered=true;
    // Observe the DMA kick only. The real normal-mode DMA and GIF arbiter submit the packet.
    callbackReturned=true;
}
void irq(uint8_t* ram,R5900Context* ctx,PS2Runtime* rt){(void)rt->Load32(ram,ctx,0x1000E000);++irqCalls;ctx->pc=0;}
void observer(uint8_t* ram,R5900Context* ctx,PS2Runtime* rt){(void)rt->Load32(ram,ctx,0x1000E000);++observerCalls;ctx->pc=0;}
void entry(uint8_t* ram,R5900Context* ctx,PS2Runtime* rt){
    SET_GPR_U32(ctx,4,0);SET_GPR_U32(ctx,5,1);ps2_syscalls::ChangeThreadPriority(ram,ctx,rt);
    SET_GPR_U32(ctx,4,2);SET_GPR_U32(ctx,5,Irq);SET_GPR_U32(ctx,6,0);SET_GPR_U32(ctx,7,0);ps2_syscalls::AddIntcHandler(ram,ctx,rt);
    const uint32_t param[]={0,Observer,0x45000,0x4000,0,127,0};std::memcpy(ram+0x30000,param,sizeof(param));
    SET_GPR_U32(ctx,4,0x30000);ps2_syscalls::CreateThread(ram,ctx,rt);const uint32_t tid=GPR_U32(ctx,2);
    SET_GPR_U32(ctx,4,tid);SET_GPR_U32(ctx,5,0);ps2_syscalls::StartThread(ram,ctx,rt);
    rt->Store32(ram,ctx,0x1000A020,Packet/16);rt->Store32(ram,ctx,0x1000A010,0x100000);
    rt->Store8(ram,ctx,0x1000A001,1);
    storeReturned=true;
    if(rt->isStopRequested()){afterStop=true;return;}
    ps2_syscalls::SleepThread(ram,ctx,rt);ctx->pc=0;
}
void run(unsigned session,bool saturated,bool cancel){
    irqCalls=0;observerCalls=0;ioDepth=0;guestDepth=0;callbackEntered=false;callbackReturned=false;storeReturned=false;afterStop=false;
    pacingCheckpoint("BEGIN session=%u saturated=%u cancel=%u\n",session,unsigned(saturated),unsigned(cancel));
    PS2Runtime rt;
    if(!rt.initialize("guest byte pressure fixture")){check(false,"runtime initialize");return;}
    reoByteSetup(Cap);check(reoByteOrdinary(),"ordinary async software path");
    PS2Memory::HwBridgeCallbacks bridge{};bridge.onDmaStart=dma;bridge.user=&rt;rt.memory().setHwBridge(bridge);
    rt.registerFunction(Entry,entry);rt.registerFunction(Irq,irq);rt.registerFunction(Observer,observer);rt.cpu().pc=Entry;
    fillPacket(rt.memory().getRDRAM()+0x100000,511);
    ps2GsSetDispatchTestGate(true);
    // Leave one packet's room in matched control; same total payload after admission.
    unsigned count=Cap/Packet-(saturated?0:1);std::vector<uint8_t> packet(Packet);
    for(unsigned i=0;i<count;++i){fillPacket(packet.data(),i+1);rt.gs().processGIFPacket(packet.data(),Packet);}
    check(waitFor([]{return ps2GsDispatchTestGateWaiting();}),"worker parked");
    auto initial=snapshot();check(initial.bytes==count*Packet && initial.completed==0 && initial.waits==0,"initial accounting and no completion");
    memoryCheckpoint("prefilled",session);
    std::thread coordinator([&]{
        bool reached=waitFor([&]{return callbackEntered && (saturated?snapshot().waits>0:storeReturned.load());});
        check(reached,"guest DMA reached intended admission state");
        auto before=snapshot();auto irqBefore=irqCalls.load(),obsBefore=observerCalls.load();
        check(ioDepth==1 && guestDepth>0,"DMA callback holds actual IO and guest ownership");
        if(saturated){
            check(before.waits>0 && before.depth==2 && before.tid>=1 && before.bytes==Cap && callbackReturned && !storeReturned,"actual byte wait under guest and IO ownership");
        }else{check(before.waits==0 && before.bytes==Cap && callbackReturned && storeReturned,"matched below-threshold DMA admitted");}
        // Bounded observation; a lack of progress is a reproduced stall, not proof of permanent deadlock.
        std::this_thread::sleep_for(std::chrono::milliseconds(200));
        auto after=snapshot();auto irqAfter=irqCalls.load(),obsAfter=observerCalls.load();
        pacingCheckpoint("WINDOW session=%u ms=200 bytes=%u waits=%u wait_io_depth=%u wait_tid=%d guest_depth=%u irq_before=%u irq_after=%u observer_before=%u observer_after=%u callback_returned=%u store_returned=%u\n",session,after.bytes,after.waits,after.depth,after.tid,guestDepth.load(),irqBefore,irqAfter,obsBefore,obsAfter,unsigned(callbackReturned.load()),unsigned(storeReturned.load()));
        check(ps2GsDispatchTestGateWaiting() && after.completed==0 && after.bytes==Cap,"worker stayed gated during observation");
        if(saturated)check(irqAfter==irqBefore && obsAfter==obsBefore && callbackReturned && !storeReturned,"REPRODUCED hard-byte wait stalls IRQ and other guest progress");
        else check(irqAfter>irqBefore && obsAfter>0,"control IRQ and other guest progress with GS gated");
        if(cancel){rt.requestStop();return;}
        ps2GsSetDispatchTestGate(false);
        check(waitFor([&]{return storeReturned && observerCalls>0 && irqCalls>irqAfter;}),"guest and IRQ recover after host releases gate");
        rt.gs().refreshDisplaySnapshot();
        check(rt.gs().getContextFrame(0).fbp==511,"last DMA packet applied in FIFO order");
        check(snapshot().bytes==0,"all byte charges retired");
        memoryCheckpoint("drained",session);rt.requestStop();
    });
    rt.run();coordinator.join();
    if(cancel)check(callbackReturned && storeReturned && afterStop,"stop unwinds blocked DMA without normal continuation");
    check(snapshot().bytes==0,"worker shutdown clears byte accounting");
    pacingCheckpoint("END session=%u irq=%u observer=%u checks=%u failures=%u\n",session,irqCalls.load(),observerCalls.load(),checks.load(),failures.load());
}
}
int runFixture(int,char**){
    setenv("REO_HEADLESS","1",1);setenv("REO_GS_THREAD","1",1);setenv("REO_GS_DISPATCH_PACE","2",1);setenv("REO_GS_STATE_PACKET_NO_PACE","0",1);setenv("REO_GS_DISPATCH_PACE_TEST_GATE","1",1);
    run(0,false,false);run(1,true,false);run(2,true,true);run(3,false,false);
    pacingCheckpoint("CHARACTERIZATION %u/%u checks passed; hard-byte stall is a known defect candidate, not a correctness pass\n",checks.load()-failures.load(),checks.load());
    return failures?1:0;
}
