"""Differentially execute the exact local generated bodies and their patched copies."""
import sys, tempfile, subprocess, re
from pathlib import Path
d=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(d))
from prepare_walks import sites,heap,bulk,prepare,gen
prepare()
with tempfile.TemporaryDirectory() as temp:
    p=Path(temp)
    fixture=(d.parent/'00.12/checks/guest_fixture.h').read_text()
    fixture=fixture.replace('    bool shouldPreempt', '    static bool isSpecialAddress(unsigned p){return p>=0x2000000;}\n    bool shouldPreempt')
    (p/'ps2_runtime.h').write_text(fixture+'\ninline bool ps2PathWatchIntersects(uint32_t,uint32_t){return false;}\nconstexpr unsigned PS2_RAM_SIZE=32<<20, ps2RamBackingBytes=32<<20;\n')
    for hdr in ['ps2_runtime_macros.h','ps2_plain_access_begin.hpp','ps2_plain_access_end.hpp','ps2_recompiled_stubs.h','ps2_syscalls.h','ps2_stubs.h']:(p/hdr).touch()
    (p/'perf.h').write_text('inline bool xbFlag(const char*){return true;} inline unsigned long long sceKernelGetProcessTimeWide(){return 0;}\n')
    paths=[next(gen.glob(f'*_0x{pc:x}.cpp')) for pc in [*sites,*heap,*bulk,0x1d72b0,0x1d5ce0,0x1e7970,0x15efb0,0x15f750]]
    args='(uint8_t*,R5900Context*,PS2Runtime*)'
    (p/'ps2_recompiled_functions.h').write_text('#pragma once\n'+''.join(f'void {src.stem}{args};\n' for src in paths)+'void sub_0015ECB0_0x15ecb0'+args+'; void sub_001DC550_0x1dc550'+args+'; void sub_001DC5A0_0x1dc5a0'+args+';')
    lines=['#include "ps2_runtime.h"','#include "ps2_recompiled_functions.h"','#include <cstdlib>', 'void xbInstallWalks(PS2Runtime&);','unsigned heapHits[4]; void xbHeapWork(unsigned k,unsigned n,uint64_t){heapHits[k]+=n;}', 'unsigned records; void xbWalkWork(unsigned n,uint64_t){records+=n;}',
        'namespace reo_parent_natural {std::atomic<std::size_t> actualOwnerBindingCount; [[noreturn]] void refuseUnguardedSource(std::uint32_t){abort();}}',
        'void service(uint8_t*,R5900Context*,PS2Runtime*){abort();}', 
        'void sub_001DC550_0x1dc550(uint8_t*,R5900Context* c,PS2Runtime*){SET_GPR_U32(c,2,0x40000);c->pc=GPR_U32(c,31);}',
        'void sub_001DC5A0_0x1dc5a0(uint8_t*,R5900Context* c,PS2Runtime*){SET_GPR_U32(c,2,0xb0000);c->pc=GPR_U32(c,31);}',
        'void sub_0015ECB0_0x15ecb0(uint8_t*,R5900Context* c,PS2Runtime*){SET_GPR_U32(c,2,0x98000);c->pc=GPR_U32(c,31);}',
        'unsigned bulkHits[4]; void xbBulkWork(unsigned k,unsigned n){bulkHits[k]+=n;}',
        'void setup(PS2Runtime& rt){rt.registerFunction(0x15ecb0,sub_0015ECB0_0x15ecb0);rt.registerFunction(0x1dc550,sub_001DC550_0x1dc550);rt.registerFunction(0x1dc5a0,sub_001DC5A0_0x1dc5a0);' ]
    for src in paths:lines.append(f'rt.registerFunction({src.stem.split("_")[-1]},{src.stem});')
    lines.append('}')
    (p/'driver.cpp').write_text('\n'.join(lines)+(d/'checks/walk_fixture.inc').read_text())
    subprocess.run(['clang++','-O2','-std=c++20','-I'+str(p),'-I'+str(d/'src'),*paths,d/'src/private_walks.cpp',p/'driver.cpp','-o',p/'check'],check=True)
    subprocess.run([p/'check'],check=True)
