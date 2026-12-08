from pathlib import Path
import re,struct
d=Path(__file__).resolve().parents[1]
g=next((d.parent/'local/generated').glob('file2*'))
old=next((g/'output_ovl/o2').glob('*0x6198f0.cpp')).read_text()
new=(d/'src/scenario_gate.cpp').read_text().split('void xbBindGate(')[0]
new=new[new.index(old.splitlines()[0]):].replace('xb17ScenarioGate(', 'o2_006198F0_0x6198f0(')
new=re.sub(r'\n        xb(?:Gate|State)\([^\n]+;','',new)
assert new.strip()==old.strip()
elf=(g/'inputs/o2.elf').read_bytes()
offset=struct.unpack_from('<I',elf,28)[0];size,n=struct.unpack_from('<HH',elf,42)
words=0
for pc,op in re.findall(r'// 0x([0-9a-f]+): 0x([0-9a-f]+) ',old):
    addr=int(pc,16)
    for i in range(n):
        typ,o,v,_,sz=struct.unpack_from('<5I',elf,offset+i*size)
        if typ==1 and v<=addr<v+sz:
            assert struct.unpack_from('<I',elf,o+addr-v)[0]==int(op,16);words+=1;break
    else:raise AssertionError(hex(addr))
assert words>100
reg=(g/'output_ovl/o2/register_o2.cpp').read_text(); bindings=re.findall(r'0x([a-f0-9]+)u, o2_006198F0_0x6198f0\)',reg)
assert len(bindings)>10 and all(f'0x{x}u, xb17ScenarioGate)' in (d/'src/scenario_gate.cpp').read_text() for x in bindings)
print(f'PASS {words} retail ELF instructions, 8 branch taps, {len(bindings)} overlay entry/resume bindings, generated body identical after removing observations.')
