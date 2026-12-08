from pathlib import Path
import sys, re, struct
root=Path(__file__).resolve().parents[2]
sys.dont_write_bytecode=True
sys.path.insert(0,str(root/'X-B02/00.17'))
from retail_elf import listing
for pc in [0x1D64D0,0x1D65B0,0x1D6BE0,0x1D5CE0,0x1D5D20,0x1D5DA0,0x1D5EC0,0x1D5F70,0x1D60E0,0x1D61C0,0x15ABA0,0x1DD670,0x15EDC8]:
 words=listing(pc)
 assert words and min(words)==pc
 print(f'{pc:08x}  {len(words)} generated instruction words agree with private SLUS_209.84')

kit=next((root/'X-B02/local/generated').glob('file2*/inputs/o0.elf'))
data=kit.read_bytes()
ph,=struct.unpack_from('<I',data,28)
size,n=struct.unpack_from('<HH',data,42)
segments=[struct.unpack_from('<5I',data,ph+i*size) for i in range(n)]
for pc in (0x393040,0x393130):
 src=next((kit.parents[1]/'output_ovl/o0').glob(f'*_0x{pc:x}.cpp'))
 words=re.findall(r'// 0x([0-9a-f]+): 0x([0-9a-f]+)  ',src.read_text())
 assert words and int(words[0][0],16)==pc
 for a,w in words:
  addr=int(a,16)
  _,off,va,_,_=next(s for s in segments if s[0]==1 and s[2]<=addr and addr+4<=s[2]+s[4])
  assert struct.unpack_from('<I',data,off+addr-va)[0]==int(w,16)
 print(f'{pc:08x}  {len(words)} generated instruction words agree with private overlay 0 ELF')
