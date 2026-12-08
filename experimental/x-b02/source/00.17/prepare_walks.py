"""Materialize the selected private incremental overrides from the matching local listing."""
from pathlib import Path
import re
from retail_elf import listing
out=Path(__file__).resolve().parent
gen=next((out.parent/'local/generated').glob('file2*/output'))
# PC, record layout, pointer register, ordinal register, signed bound register.
sites={
    0x1d5c30:[(0x1d5c4c,'Tagged',4,7,3),(0x1d5ca8,'Length',4,3,6)],
    0x1d62e0:[(0x1d6310,'Pairs',4,3,8)],
    0x1d6340:[(0x1d6378,'Pairs',2,4,9)],
    0x1d5f70:[(0x1d5fc0,'Length',4,3,10),(0x1d5fe8,'Words',4,3,9)],
    0x1d6020:[(0x1d6070,'Length',4,3,10),(0x1d609c,'Words',5,4,9)],
    0x1d60e0:[(0x1d6134,'Length',4,3,10),(0x1d615c,'Words',4,3,9)],
}
heap={0x15f7a0:{0x15f7b8:'Vacant'},0x15f110:{0x15f19c:'Gap'},
      0x15f810:{0x15f864:'Ascending',0x15f8b0:'Descending'}}
bulk={0x1d7d50:(0x1d7da4,"skipPackedRecords"),0x1d3a10:(0x1d3a48,"skipResourceWords"),0x1dc480:(0x1dc488,"skipResourceFill"),0x1d72c0:(0x1d72e0,"skipResourceChunks")}
def write(path,data):
    if not path.exists() or path.read_text()!=data:path.write_text(data)
def prepare():
    chunks=['#include "walks.h"\n#include "heap_walks.h"\n#include "resource_spans.h"']
    bindings=[]
    reg=(gen/'register_functions.cpp').read_text()
    for pc in [*sites,*heap,*bulk]:
        loops=sites.get(pc,[])
        path=next(gen.glob(f'*_0x{pc:x}.cpp'))
        text=path.read_text()
        listing(pc) # verify every listed instruction against the original ELF
        name='xb_'+path.stem
        text=text.replace('void '+path.stem+'(', 'void '+name+'(',1)
        for addr,kind,ptr,idx,lim in loops:
            label=f'label_{addr:x}:'
            assert text.count(label)==1
            text=text.replace(label,label+f'\n    skipRecords<{kind},{ptr},{idx},{lim}>(rdram,ctx);')
        if pc in bulk:
            addr,fn=bulk[pc]
            label=f'label_{addr:x}:'
            assert text.count(label)==1
            text=text.replace(label,label+f'\n    {fn}(rdram,ctx);')
        for addr,kind in heap.get(pc,{}).items():
            label=f'label_{addr:x}:'
            assert text.count(label)==1
            text=text.replace(label,label+f'\n    skipHeap<HeapSearch::{kind}>(rdram,ctx);')
        chunks.append(text)
        entries=re.findall(r'runtime.registerFunction\((0x\w+), '+path.stem+r'\);',reg)
        assert hex(pc) in entries
        bindings.extend(f'    rt.registerFunction({entry},{name});' for entry in entries)
    chunks.append('void xbInstallWalks(PS2Runtime& rt){\n    if(!xbFlag("fast-load"))return;\n'+'\n'.join(bindings)+'\n}')
    write(out/'src/private_walks.cpp','\n'.join(chunks))
