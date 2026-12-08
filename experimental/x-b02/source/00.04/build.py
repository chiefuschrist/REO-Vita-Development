from pathlib import Path
import subprocess as sp,shlex
out=Path(__file__).resolve().parent
arm=out.parent/'build/arm'
src=out/'src'
sdk=out.parent.parent/'toolchain/vitasdk/bin'
link=shlex.split((arm/'CMakeFiles/retail.dir/link.txt').read_text())
def run(args,cwd=out): sp.run(args,cwd=cwd,check=True)
for source in ['cdvd.cpp','CD.cpp']:
    orig=next(p for p in link if p.endswith('/'+source+'.obj'))
    link[link.index(orig)]=str(out.parent/'00.03'/(source+'.obj'))
flags=(arm/'CMakeFiles/reo_core.dir/flags.make').read_text().splitlines()
opts=[v for l in flags if l.startswith(('CXX_FLAGS =','CXX_INCLUDES =','CXX_DEFINES =')) for v in shlex.split(l.split(' = ',1)[1])]
source='ps2_runtime_vita.cpp'
obj=out/(source+'.obj')
run([link[0],*opts,'-I'+str(out.parent/'build/retail-runtime-p08b-source'),'-c',src/source,'-o',obj])
orig=next(p for p in link if p.endswith('/'+source+'.obj'))
link[link.index(orig)]=str(obj)
link.remove('-lpthread')
link.insert(1,'-pthread')
link[link.index('-o')+1]=str(out/'retail')
run(link,arm)
run([sdk/'vita-elf-create','retail','retail.velf'])
run([sdk/'vita-make-fself','-c','-s','retail.velf','eboot.bin'])
run([sdk/'vita-mksfoex','-s','APP_VER=00.04','-s','TITLE_ID=REOXRT001','REO X-B02 Retail','param.sfo'])
run([sdk/'vita-pack-vpk','-s','param.sfo','-b','eboot.bin','REO-X-B02-00.04.vpk'])
