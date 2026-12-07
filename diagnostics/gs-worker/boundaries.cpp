// This component harness has no guest CPU, interrupts, VIF profiling or GPU backend.
#include "Kernel/Syscalls/Interrupt.h"
#include "ps2_guest_sched.h"
#include "resident_vif_live_hooks.h"
#include <cstdlib>

int ps2_sched::currentThread() { return -1; }
bool ps2VifKickVuProfileActive() noexcept { return false; }
void ps2VifKickStageRecord(unsigned, uint64_t, uint64_t, uint64_t) noexcept { std::abort(); }
uint64_t ps2_syscalls::GetCurrentVSyncTick() { std::abort(); }
void ps2_syscalls::raiseIntcInterrupt(uint32_t) { std::abort(); }
void reo_resident_live::beforeGsReset() { std::abort(); }
