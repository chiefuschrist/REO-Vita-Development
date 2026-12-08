"""Cross-check the generated listing against the privately extracted little-endian retail ELF."""
from pathlib import Path
import re, struct, hashlib
root=Path(__file__).resolve().parent
kit=root.parent
elf=next((kit.parents[1]/'REO-Vita/local/disc-cache').glob('*/data/SLUS_209.84'))
data=elf.read_bytes()
ph,=struct.unpack_from('<I',data,28)
size,n=struct.unpack_from('<HH',data,42)
loads=[]
for i in range(n):
    typ,off,va,pa,filesz=struct.unpack_from('<5I',data,ph+i*size)
    if typ==1:loads.append((va,va+filesz,off))
def read(addr,n):
    for va,end,off in loads:
        if va<=addr and addr+n<=end:return data[off+addr-va:off+addr-va+n]
    raise ValueError(hex(addr))
def listing(pc):
    src=next((kit/'local/generated').glob(f'file2*/output/*_0x{pc:x}.cpp'))
    out={}
    for a,w,ins in re.findall(r'// 0x([0-9a-f]+): 0x([0-9a-f]+)  ([^\n]+)',src.read_text()):
        a=int(a,16);w=int(w,16);assert read(a,4)==struct.pack('<I',w),(hex(a),hex(w))
        out[a]=ins.strip()
    return out
if __name__=='__main__':
    import sys
    for a in sys.argv[1:]:
        p=int(a,16);out=listing(p)
        (root/'logs'/f'{p:08x}.asm').write_text(''.join(f'{x:08x} {s}\n' for x,s in sorted(out.items())))
        print(f'{p:08x} {len(out)} verified instruction words')
