"""Compile the selected private generated functions and candidate hooks on the host."""
from pathlib import Path
import tempfile, struct,re, subprocess,shutil
d=Path(__file__).resolve().parent
candidate=d.parent
kit=candidate.parent
g=next((kit/'local/generated').glob('file2*/output')).parent
pcs='1483c0 58d260 58d3a0 59a280 599670 599e70 599600 599b80 397e90 3974a0 396fe0 397500'.split()
movie=(candidate/'src/movie_boot.cpp').read_text()
card=(candidate/'src/card_boot.cpp').read_text()
with tempfile.TemporaryDirectory() as tmp:
    p=Path(tmp)
    shutil.copy(d/'guest_fixture.h',p/'Common.h')
    (p/'perf.h').write_text('bool xbFlag(const char*);\n')
    (p/'retail_boot_trace.h').write_text('void reoRetailMark(const char*);\n')
    ram=bytearray(32<<20)
    elf=next((kit.parents[1]/'REO-Vita/local/disc-cache').glob('*/data/SLUS_209.84'))
    for f in [elf,g/'inputs/o0.elf',g/'inputs/o1.elf']:
        data=f.read_bytes()
        ph,=struct.unpack_from('<I',data,28);size,n=struct.unpack_from('<HH',data,42)
        for i in range(n):
            k,o,v,_,z=struct.unpack_from('<5I',data,ph+i*size)
            if k==1:ram[v:v+z]=data[o:o+z]
    (p/'ram').write_bytes(ram)
    bodies=[];actual={};names=set(re.findall(r'\b(o[01]_\w+_0x[0-9a-f]+)',movie))
    for x in pcs:
        pc=int(x,16)
        src=g/('output' if pc<0x380000 else 'output_ovl/o0' if pc<0x580000 else 'output_ovl/o1')
        f=next(src.glob(f'*_0x{x}.cpp'));s=f.read_text()
        for a,w in re.findall(r'// 0x([0-9a-f]+): 0x([0-9a-f]+)',s):
            assert int(w,16)==struct.unpack_from('<I',ram,int(a,16))[0],a
        actual[x]=f.stem
        names.update(re.findall(r'\b((?:sub|o[01])_\w+_0x[0-9a-f]+)\(',s))
        bodies.append(re.sub(r'^#include .*$', '',s,flags=re.M))
    args='uint8_t* ram,R5900Context* c,PS2Runtime* rt'
    decl=''.join(f'void {name}({args});\n' for name in sorted(names))
    for hdr in ['o0_functions.h','o1_functions.h']:(p/hdr).write_text('#pragma once\n'+decl)
    impl=['#include "Common.h"\n#include "o0_functions.h"\nvoid service('+args+');\n',*bodies]
    for name in sorted(names-set(actual.values())):impl.append(f'void {name}({args}){{ service(ram,c,rt); }}')
    setup=['void setup(PS2Runtime& rt){']
    for pc in set(re.findall(r'(?:bind|base)<0x([0-9a-f]+)>',card+movie))|{'741000','741004'}:
        setup.append(f'rt.registerFunction(0x{pc},service);')
    for name in sorted(names):setup.append(f'rt.registerFunction(0x{name.split("_0x")[1]},{name});')
    (p/'generated.cpp').write_text('\n'.join(impl+setup+['}']))
    exe=p/'verify'
    subprocess.run(['clang++','-std=c++20','-O0','-I'+str(p),'-I'+str(candidate/'src'),'-I'+str(kit/'00.10/src'),p/'generated.cpp',candidate/'src/card_boot.cpp',candidate/'src/movie_boot.cpp',d/'guest_test.cpp','-o',exe],check=True)
    for extra in ([],['flags']):subprocess.run([exe,p/'ram',*extra],check=True)
