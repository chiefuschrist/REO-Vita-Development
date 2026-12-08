from retail_elf import listing,kit,root
from pathlib import Path
import re,struct,sys
overlay=next((kit/'local/generated').glob('file2*/inputs/o1.elf')).read_bytes()
ph,=struct.unpack_from('<I',overlay,28)
size,n=struct.unpack_from('<HH',overlay,42)
loads=[struct.unpack_from('<5I',overlay,ph+i*size) for i in range(n)]
for arg in sys.argv[1:]:
 pc=int(arg,16)
 if pc<0x580000: lines=listing(pc)
 else:
    f=next((kit/'local/generated').glob(f'file2*/output_ovl/o1/*_0x{pc:x}.cpp'))
    lines={}
    for addr,word,ins in re.findall(r'// 0x([0-9a-f]+): 0x([0-9a-f]+)  ([^\n]+)',f.read_text()):
        a=int(addr,16)
        t,o,v,_,z=next(row for row in loads if row[0]==1 and row[2]<=a<row[2]+row[4])
        assert struct.unpack_from('<I',overlay,o+a-v)[0]==int(word,16)
        lines[a]=ins.strip()
 (root/'logs'/f'{pc:08x}.asm').write_text(''.join(f'{a:08x} {s}\n' for a,s in sorted(lines.items())))
