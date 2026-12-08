from pathlib import Path
import re
from prepare_walks import write
def prepare_stage(out):
    gen=next((out.parent/'local/generated').glob('file2*/output_ovl/o2'))
    p=next(gen.glob('*0x6198f0.cpp'));s=p.read_text()
    name='xb17ScenarioGate';s=s.replace(p.stem+'(',name+'(')
    for i,pc in enumerate([0x619920,0x619930,0x619958,0x6199a8,0x6199b4,0x6199cc,0x6199ec,0x6199fc]):
        key=f'branch_taken_0x{pc:x}'
        s,n=re.subn(r'(const bool '+key+r' = [^;]+;)',r'\1'+f'\n        xbGate({i},{key},GPR_U32(ctx,2),GPR_U32(ctx,3),GPR_U32(ctx,4));',s)
        assert n==1
    key="xbGate(0,"
    assert s.count(key)==1
    s=s.replace(key,'xbState(READ8(0x4db454),READ8(0x4db436),READ8(0x4db437),READ8(0x4db3b8),READ32(0x4db3a8),READ32(0x4db458));\n        '+key)
    reg=(gen/'register_o2.cpp').read_text().splitlines()
    bindings=[line.replace('runtime.','rt.').replace(p.stem,name) for line in reg if ', '+p.stem+');' in line]
    assert len(bindings)>10
    write(out/'src/scenario_gate.cpp','void xbState(unsigned,unsigned,unsigned,unsigned,unsigned,unsigned);\nvoid xbGate(unsigned,bool,unsigned,unsigned,unsigned);\n'+s+'\nvoid xbBindGate(PS2Runtime& rt){\n'+'\n'.join(bindings)+'\n}\n')
