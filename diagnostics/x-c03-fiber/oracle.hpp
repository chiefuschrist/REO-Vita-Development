#pragma once
#include "policy.hpp"
#include <cstdio>
#include <cstring>
// Independent literal postconditions. Characters encode slot state, tokens,
// suspension for A then B. The sole 'R' identifies the expected owner.
struct Step { Op op; unsigned id, arg; const char* after; };
inline constexpr Step script[] = {
    {Op::start,0,4,"r0.i0."}, {Op::pick,0,0,"R0.i0."},
    {Op::wake,0,0,"R1.i0."}, {Op::wake,0,0,"R2.i0."},
    {Op::sleep,0,0,"R1.i0."}, {Op::sleep,0,0,"R0.i0."},
    {Op::sleep,0,0,"s0.i0."}, {Op::suspend,0,0,"s0!i0."},
    {Op::external,0,0,"r0!i0."}, {Op::pick,0,0,"r0!i0."},
    {Op::release,0,0,"r0.i0."}, {Op::pick,0,0,"R0.i0."},
    {Op::start,1,4,"R0.r0."}, {Op::pick,0,0,"R0.r0."},
    {Op::priority,1,2,"R0.r0."}, {Op::pick,0,0,"r0.R0."},
    {Op::sleep,1,0,"r0.s0."}, {Op::pick,0,0,"R0.s0."},
    {Op::cancel,1,0,"R0.t0."}, {Op::retire,1,0,"R0.i0."},
    {Op::start,1,1,"R0.r0."}, {Op::pick,0,0,"r0.R0."},
    {Op::cancel,1,0,"r0.t0."}, {Op::retire,1,0,"r0.i0."},
    {Op::pick,0,0,"R0.i0."}, {Op::cancel,0,0,"t0.i0."},
    {Op::retire,0,0,"i0.i0."}
};
template<class Backend> bool exercise(Backend& backend, unsigned& completed) {
    Policy policy;
    completed=0;
    for (auto step:script) {
        if (!backend.before(step,policy) || !policy.apply(step.op,step.id,step.arg) ||
            !backend.after(step,policy)) return false;
        char observed[7]{};
        int owner=-1;
        for (int i=0;i<2;++i) {
            const auto& slot=policy.slots[i];
            observed[i*3]="irRst"[int(slot.state)];
            observed[i*3+1]=char('0'+slot.tokens);
            observed[i*3+2]=slot.suspended?'!':'.';
            if(step.after[i*3]=='R')owner=i;
        }
        if (std::strcmp(observed,step.after) || policy.owner!=owner) {
            std::printf("step=%u expected=%s observed=%s owner=%d expectedOwner=%d\n",
                        completed,step.after,observed,policy.owner,owner);
            return false;
        }
        ++completed;
    }
    return true;
}
