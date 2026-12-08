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
for source,target,includes in [
    ('ps2_runtime_vita.cpp','reo_core',[root/'build/retail-runtime-p08b-source']),
    ('RPC.cpp','reo_core',[rt/'Kernel/Syscalls']),
    ('Sync.cpp','reo_core',[rt/'Kernel/Syscalls']),
    ('retail_boot_trace.cpp','reo_handwritten',[]),
    ('cdvd.cpp','reo_handwritten',[root/'00.03/src',reo/'runtime/cdvd'])]:
    flags=(arm/f'CMakeFiles/{target}.dir/flags.make').read_text().splitlines()
    opts=[v for l in flags if l.startswith(('CXX_FLAGS =','CXX_INCLUDES =','CXX_DEFINES =')) for v in shlex.split(l.split(' = ',1)[1])]
    obj=out/(source+'.obj')
    if not obj.exists() or obj.stat().st_mtime < max((src/source).stat().st_mtime,(src/'boot_event.h').stat().st_mtime):
        sp.run([link[0],*opts,*['-I'+str(i) for i in includes],'-c',src/source,'-o',obj],check=True)
    # Core has two RPC.cpp objects; replace only the syscall implementation.
    if source=='RPC.cpp':
        old=next(p for p in link if p.endswith('Kernel/Syscalls/RPC.cpp.obj'))
        link[link.index(old)]=str(obj)
    else: replace(source,obj,target)
link.remove('-lpthread')
link.insert(1,'-pthread')
link[link.index('-o')+1]=str(out/'retail')
sp.run(link,cwd=arm,check=True)
for cmd in [['vita-elf-create','retail','retail.velf'],['vita-make-fself','-c','-s','retail.velf','eboot.bin'],['vita-mksfoex','-s','APP_VER=00.05','-s','TITLE_ID=REOXRT001','REO X-B02 Retail','param.sfo'],['vita-pack-vpk','-s','param.sfo','-b','eboot.bin','REO-X-B02-00.05.vpk']]:
    sp.run([sdk/cmd[0],*cmd[1:]],cwd=out,check=True)
