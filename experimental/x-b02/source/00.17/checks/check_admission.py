"""Execute the retail post-update continuation and both actual guest signed-byte reads."""
from pathlib import Path
import re
import subprocess
import tempfile

candidate = Path(__file__).resolve().parents[1]
overlay = next((candidate.parent / "local/generated").glob("file2*/output_ovl/o2"))
files = [candidate / "src/scenario_gate.cpp"]
files += [next(overlay.glob("*_0x" + pc + ".cpp")) for pc in ("619d10", "619d20")]
bodies = [re.sub(r"^#include .*", "", path.read_text(), flags=re.M) for path in files]
functions = set(re.findall(r"\b((?:sub|o[012])_\w+_0x[0-9a-f]+)\(", "\n".join(bodies)))
signature = "(uint8_t* ram,R5900Context* c,PS2Runtime* rt)"
source = ['#include "guest_fixture.h"', '#include <cstddef>',
          'namespace reo_parent_natural {std::atomic<std::size_t> actualOwnerBindingCount{};'
          '[[noreturn]] void refuseUnguardedSource(uint32_t){std::abort();}}']
source.extend("void " + name + signature + ";" for name in sorted(functions))
source.extend(bodies)
for name in sorted(functions - {path.stem for path in files[1:]}):
    source.append("void " + name + signature + "{ service(ram,c,rt); }")
source.append(r"""
unsigned observations[2], values[2];
void xbState(unsigned,unsigned,unsigned,unsigned,unsigned,unsigned){std::abort();}
void xbGate(unsigned id,bool taken,unsigned value,unsigned,unsigned){
    assert(id==6 || id==7); observations[id-6]=1+unsigned(taken); values[id-6]=value;
}
// Stop at the first external call after the decision. Distinct return addresses
// distinguish the two rejected paths even though both call the same routine.
void service(uint8_t*,R5900Context* ctx,PS2Runtime*) {throw GPR_U32(ctx,31);}
int main(){
    std::vector<uint8_t> ram(1<<23);
    PS2Runtime rt;
    for(unsigned a : {0,1,128,255}) for(unsigned b : {0,1,128,255}){
        ram[0x4db3b8]=a; ram[0x4db436]=b;
        observations[0]=observations[1]=0;
        R5900Context ctx{};ctx.pc=0x6199e4;
        unsigned ra=0;
        try { xb17ScenarioGate(ram.data(),&ctx,&rt); } catch(unsigned r) { ra=r; }
        assert(ra==(a?0x619b48u:b?0x619b74u:0x619a0cu));
        assert(observations[0]==1u+bool(a) && observations[1]==(a?0u:1u+bool(b)));
        assert(values[0]==uint32_t(int8_t(a)));
        if(!a)assert(values[1]==uint32_t(int8_t(b)));
    }
    puts("PASS 16 post-active-update guest executions: both zero reached the retail admission call; signed nonzero selected the correct distinct alternate return site.");
}""")
with tempfile.TemporaryDirectory() as tmp:
    src = Path(tmp) / "admission.cpp"
    src.write_text("\n".join(source))
    exe = src.with_suffix("")
    subprocess.run(["clang++", "-std=c++20", "-O1", "-I", candidate.parent / "00.12/checks",
                    src, "-o", exe], check=True)
    subprocess.run([exe], check=True)
