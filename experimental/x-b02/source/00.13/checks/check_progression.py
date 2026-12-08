"""Compile the selected private generated functions and candidate hooks on the host."""
from pathlib import Path
import tempfile, struct,re, subprocess,shutil
d=Path(__file__).resolve().parent
candidate=d.parent
kit=candidate.parent
g=next((kit/'local/generated').glob('file2*/output')).parent
pcs='1483c0 58d260 58d3a0 59a280 599670 599e70 599600 599b80 397e90 3974a0 396fe0 397500 599690 58d470 58daa0 59b170 12b0d8 12b570 12b280 12b5d8 12b640 12b6a0 12b1b0 1e8510 13cb90 1e10f0 1e7d00 1e7ef0 1e11f0 1e1240 13c2c0 59ca60 59d050 58db60 143980 143720 6190c0 6191b0 6198f0 619bb0 619d30'.split()
movie=(candidate/'src/movie_boot.cpp').read_text()
old=kit/'00.11/src'
card=(old/'card_boot.cpp').read_text()
reo=next((kit/'upstream/reference').glob('reo*/*'))
with tempfile.TemporaryDirectory() as tmp:
    p=Path(tmp)
    reference=kit/'00.12'
    fixture=(reference/'checks/guest_fixture.h').read_text().replace('pc==0x6190c0?3:', '(pc==0x6190c0||pc==0x6191b0||pc==0x619bb0||pc==0x619d30)?3:')
    (p/'Common.h').write_text(fixture)
    (p/'perf-hooks.cpp').write_text('#include "Common.h"\nvoid xbInstallWalks(PS2Runtime&){} void xbScenarioTick(){} void xbGameplayTick(){} void xbSimulationStep(){}\n')
    (p/'perf.h').write_text('bool xbFlag(const char*);\n')
    (p/'retail_boot_trace.h').write_text('void reoRetailMark(const char*);\n')
    # Use the local SDK's real button constants. Only the sampling device is modeled.
    ctrl=(kit.parent/'toolchain/vitasdk/arm-vita-eabi/include/psp2common/ctrl.h').read_text()
    (p/'psp2').mkdir()
    enum=ctrl[ctrl.index('SCE_CTRL_SELECT'):ctrl.index('SCE_CTRL_POWER')]
    (p/'psp2/ctrl.h').write_text('#pragma once\n#include <cstdint>\nenum { '+enum+' SCE_CTRL_MODE_ANALOG=1 };\nstruct SceCtrlData { uint64_t timeStamp; uint32_t buttons; uint8_t lx,ly,rx,ry; };\nint sceCtrlSetSamplingMode(int);int sceCtrlPeekBufferPositive(int,SceCtrlData*,int);\n')
    # Extract the exact candidate record writer, isolating the asynchronous publisher.
    bridge=(reference/'src/reo_hw_bridge.cpp').read_text()
    begin=bridge.index('reo_source_instrumentation::bankCell(rd, rec + 0) =')
    end=bridge.index('std::atomic_thread_fence',begin)
    (p/'record.inc').write_text(bridge[begin:end])
    begin=bridge.index('bool stateQuery = false;')
    end=bridge.index('return true;',begin)
    (p/'dbc.inc').write_text(bridge[begin:end])
    ram=bytearray(32<<20)
    elf=next((kit.parents[1]/'REO-Vita/local/disc-cache').glob('*/data/SLUS_209.84'))
    for f in [elf,g/'inputs/o0.elf',g/'inputs/o1.elf']:
        data=f.read_bytes()
        ph,=struct.unpack_from('<I',data,28);size,n=struct.unpack_from('<HH',data,42)
        for i in range(n):
            k,o,v,_,z=struct.unpack_from('<5I',data,ph+i*size)
            if k==1:ram[v:v+z]=data[o:o+z]
    (p/'ram').write_bytes(ram)
    bodies=[];actual={};names=set(re.findall(r'\b(o[012]_\w+_0x[0-9a-f]+)',movie))
    for x in pcs:
        pc=int(x,16)
        src=g/('output' if pc<0x380000 else 'output_ovl/o0' if pc<0x580000 else 'output_ovl/o1')
        if pc in (0x6190c0,0x6191b0,0x6198f0,0x619bb0,0x619d30):
            # o2 uses the same slot as o1. Verify its code against its own ELF.
            src=g/'output_ovl/o2'
            overlay=(g/'inputs/o2.elf').read_bytes()
            ph,=struct.unpack_from('<I',overlay,28);size,n=struct.unpack_from('<HH',overlay,42)
            segs=[struct.unpack_from('<5I',overlay,ph+i*size) for i in range(n)]
        f=next(src.glob(f'*_0x{x}.cpp'));s=f.read_text()
        for a,w in re.findall(r'// 0x([0-9a-f]+): 0x([0-9a-f]+)',s):
            if pc in (0x6190c0,0x6191b0,0x6198f0,0x619bb0,0x619d30):
                addr=int(a,16);_,o,v,_,_=next(z for z in segs if z[0]==1 and z[2]<=addr<z[2]+z[4])
                assert int(w,16)==struct.unpack_from('<I',overlay,o+addr-v)[0]
            else:assert int(w,16)==struct.unpack_from('<I',ram,int(a,16))[0],a
        actual[x]=f.stem
        names.update(re.findall(r'\b((?:sub|o[012])_\w+_0x[0-9a-f]+)\(',s))
        bodies.append(re.sub(r'^#include .*$', '',s,flags=re.M))
    args='uint8_t* ram,R5900Context* c,PS2Runtime* rt'
    decl=''.join(f'void {name}({args});\n' for name in sorted(names))
    for hdr in ['o0_functions.h','o1_functions.h','o2_functions.h']:(p/hdr).write_text('#pragma once\n'+decl)
    impl=['#include "Common.h"\n#include "o0_functions.h"\nvoid service('+args+');\n',*bodies]
    for name in sorted(names-set(actual.values())):impl.append(f'void {name}({args}){{ service(ram,c,rt); }}')
    setup=['void setup(PS2Runtime& rt){']
    for pc in set(re.findall(r'(?:bind|base)<0x([0-9a-f]+)>',card+movie))|{'741000','741004'}:
        setup.append(f'rt.registerFunction(0x{pc},service);')
    for name in sorted(names):setup.append(f'rt.registerFunction(0x{name.split("_0x")[1]},{name});')
    (p/'generated.cpp').write_text('\n'.join(impl+setup+['}']))
    exe=p/'verify'
    subprocess.run(['clang++','-std=c++20','-O0','-I'+str(p),'-I'+str(candidate/'src'),'-I'+str(reference/'src'),'-I'+str(kit/'00.10/src'),'-I'+str(reo),'-DREO_GAME_FILE2=1',p/'generated.cpp',old/'card_boot.cpp',reference/'src/input.cpp',candidate/'src/movie_boot.cpp',reference/'checks/guest_test.cpp',p/'perf-hooks.cpp','-o',exe],check=True)
    for extra in ([],['flags'],['flags','auto'],['flags','auto','physical']):subprocess.run([exe,p/'ram',*extra],check=True)
