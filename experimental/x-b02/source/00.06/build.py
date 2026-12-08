from pathlib import Path
import shlex,subprocess as sp
out=Path(__file__).resolve().parent
root=out.parent
arm=root/'build/arm'
src=out/'src'
sdk=root.parent/'toolchain/vitasdk/bin'
rt=next((root/'upstream/reference').glob('*Dependency*/PS2Recomp/ps2xRuntime/src/lib'))
reo=next((root/'upstream/reference').glob('reo*/*'))
link=shlex.split((arm/'CMakeFiles/retail.dir/link.txt').read_text())
def replace(source,obj,target):
    old=next(p for p in link if p.startswith(f'CMakeFiles/{target}.dir/') and p.endswith('/'+source+'.obj'))
    link[link.index(old)]=str(obj)
replace('CD.cpp',root/'00.03/CD.cpp.obj','reo_core')
for source,target in [('ps2_runtime_vita.cpp','reo_core'),('Sync.cpp','reo_core'),('cdvd.cpp','reo_handwritten')]:
    replace(source,root/'00.05'/(source+'.obj'),target)
old=next(p for p in link if p.endswith('Kernel/Syscalls/RPC.cpp.obj'))
link[link.index(old)]=str(root/'00.05/RPC.cpp.obj')
target='reo_handwritten'
flags=(arm/f'CMakeFiles/{target}.dir/flags.make').read_text().splitlines()
opts=[v for l in flags if l.startswith(('CXX_FLAGS =','CXX_INCLUDES =','CXX_DEFINES =')) for v in shlex.split(l.split(' = ',1)[1])]
for source in ['retail_boot_trace.cpp','reo_override_vita.cpp','texture_hotpaths.cpp']:
    obj=out/(source+'.obj')
    if not obj.exists() or obj.stat().st_mtime < (src/source).stat().st_mtime:
        sp.run([link[0],*opts,'-I'+str(root/'00.05/src'),'-I'+str(root/'build/retail-runtime-p08b-source'),'-c',src/source,'-o',obj],check=True)
    if source=='texture_hotpaths.cpp': link.insert(1,str(obj))
    else: replace(source,obj,target)
link.remove('-lpthread')
link.insert(1,'-pthread')
link[link.index('-o')+1]=str(out/'retail')
sp.run(link,cwd=arm,check=True)
for cmd in [['vita-elf-create','retail','retail.velf'],['vita-make-fself','-c','-s','retail.velf','eboot.bin'],['vita-mksfoex','-s','APP_VER=00.06','-s','TITLE_ID=REOXRT001','REO X-B02 Retail','param.sfo'],['vita-pack-vpk','-s','param.sfo','-b','eboot.bin','REO-X-B02-00.06.vpk']]:
    sp.run([sdk/cmd[0],*cmd[1:]],cwd=out,check=True)
