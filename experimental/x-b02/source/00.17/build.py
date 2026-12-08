from pathlib import Path
import shlex,subprocess as sp
out=Path(__file__).resolve().parent
root=out.parent
arm=root/'build/arm'
src=out/'src'
base=root/'00.07'
sdk=root.parent/'toolchain/vitasdk/bin'
rt=next((root/'upstream/reference').glob('*Dependency*/PS2Recomp/ps2xRuntime/src/lib'))
reo=next((root/'upstream/reference').glob('reo*/*'))
link=shlex.split((arm/'CMakeFiles/retail.dir/link.txt').read_text())
def replace(source,obj,target):
    old=next(p for p in link if p.startswith(f'CMakeFiles/{target}.dir/') and p.endswith('/'+source+'.obj'))
    link[link.index(old)]=str(obj)
replace('CD.cpp',root/'00.03/CD.cpp.obj','reo_core')
replace('cdvd.cpp',root/'00.05/cdvd.cpp.obj','reo_handwritten')
link.insert(1,str(root/'00.06/texture_hotpaths.cpp.obj'))
old=next(p for p in link if p.endswith('Kernel/Syscalls/RPC.cpp.obj'))
link[link.index(old)]=str(root/'00.05/RPC.cpp.obj')
from concurrent.futures import ThreadPoolExecutor
def compile_one(spec):
    path,target,additional=spec
    source=path.name
    if source=='private_walks.cpp':return source,root/'00.16/private_walks.cpp.obj',target
    if source=='movie_boot.cpp':
        return source,root/'00.14'/(source+'.obj'),target
    if source == 'card_boot.cpp':
        return source,root/'00.11'/(source+'.obj'),target
    if source in {'input.cpp','reo_hw_bridge.cpp'}:
        return source,root/'00.12'/(source+'.obj'),target
    changed={'launcher.cpp','scenario_gate.cpp','perf.cpp','movie_boot.cpp','ps2_gs_gpu.cpp','private_walks.cpp','gxm_present.cpp','ps2_gs_rasterizer.cpp','reo_bootstrap_vita.cpp','retail_boot_trace.cpp'}
    if source not in changed:
        obj=base/(source+'.obj')
        assert obj.is_file(), obj
        return source,obj,target
    flags=(arm/f'CMakeFiles/{target}.dir/flags.make').read_text().splitlines()
    opts=[v for l in flags if l.startswith(('CXX_FLAGS =','CXX_INCLUDES =','CXX_DEFINES =')) for v in shlex.split(l.split(' = ',1)[1])]
    obj=out/(source+'.obj')
    gen=next((root/'local/generated').glob('file2*/output_ovl'))
    includes=[src,sdk.parent/'share/gcc-arm-vita-eabi/samples/common',root/'00.12/src',root/'00.11/src',root/'00.09/src',root/'00.08/src',gen/'o0',gen/'o1',gen/'o2',root/'00.10/src',root/'00.09/src',base/'src',root/'00.05/src',root/'build/retail-runtime-p08b-source',rt/'Kernel/Syscalls',rt/'Kernel/Syscalls/Helpers']
    if not obj.exists() or obj.stat().st_mtime<max(p.stat().st_mtime for p in [path,*src.rglob('*.h'),*src.glob('*.inc')]):
        print('Compile', source,flush=True)
        sp.run([link[0],*opts,*['-I'+str(p) for p in includes],*additional,'-c',path,'-o',obj],check=True)
    return source,obj,target
spec=[(src/s,'reo_core',[]) for s in ['ps2_runtime_vita.cpp','Thread.cpp','Sync.cpp','Interrupt.cpp','ps2_vif1_interpreter.cpp','ps2_vu1.cpp','ps2_gs_gpu.cpp','ps2_gs_rasterizer.cpp']]
spec += [(src/s,'reo_handwritten',[]) for s in ['input.cpp','platform.cpp','reo_override_vita.cpp','display.cpp','perf.cpp','retail_boot_trace.cpp']]
extra=['perf.cpp','quad.cpp','gxm_present.cpp','VitaGxmMemory.cpp','VitaGxmDisplay.cpp']
spec += [(src/s,'reo_handwritten',[]) for s in extra[1:]]
vu=next((root/'local/generated').glob('vu-file2*/specialized'))
native=reo/'recomp/overrides/native_geometry'
routes=['-I'+str(vu),'-I'+str(native),'-DREO_VU_HAS_DEFAULT_PROGRAM_TABLE=1','-DREO_HAVE_GENERATED_VU_PROGRAMS=1','-DREO_HAVE_NATIVE_GEOMETRY=1']
spec.append((reo/'recomp/overrides/reo_vu_specialized.cpp','reo_handwritten',routes))
spec.append((vu/'reo_vu_specialized_generated.cpp','reo_handwritten',routes))
spec.append((native/'reo_vu_native_geometry.cpp','reo_handwritten',routes+['-I'+str(src/'native-compat'),'-DREO_HAVE_NATIVE_STATIC_GEOMETRY=1','-DREO_HAVE_NATIVE_MULTIBONE_GEOMETRY=1']))
spec += [(src/s,'reo_handwritten',[]) for s in ['card_boot.cpp','movie_boot.cpp','reo_bootstrap_vita.cpp','reo_hw_bridge.cpp']]
extra+=['card_boot.cpp','movie_boot.cpp','reo_vu_specialized_generated.cpp','reo_vu_native_geometry.cpp']
from prepare_stage import prepare_stage
prepare_stage(out)
spec += [(src/name,'reo_handwritten',[]) for name in ['launcher.cpp','scenario_gate.cpp']]
extra+=['launcher.cpp','scenario_gate.cpp']
common=sdk.parent/'share/gcc-arm-vita-eabi/samples/common'
dbg=out/'debugScreen.o'
sp.run([sdk/'arm-vita-eabi-gcc','-O2','-mcpu=cortex-a9','-mfpu=neon','-mfloat-abi=hard','-c',common/'debugScreen.c','-o',dbg],check=True)
link.insert(1,str(dbg))
link.append('-lScePower_stub')
from prepare_walks import prepare
prepare()
from prepare_walks import write
shaders=next((root.parent/'build').glob('shacc-full.*/compiled-gxp'))
for file,symbol in [('tfx_f','hwShader'),('tfx_psm16_f','hwShader16'),('tfx_gs_blend_f','hwBlendShader')]:
    gxp=(shaders/('vitasx2_'+file+'.gxp')).read_bytes()
    write(src/{'tfx_f':'hw_shader.h','tfx_psm16_f':'hw_shader16.h','tfx_gs_blend_f':'hw_blend_shader.h'}[file],'alignas(16) static const unsigned char '+symbol+'[]={\n'+'\n'.join(','.join(str(x) for x in gxp[i:i+32])+',' for i in range(0,len(gxp),32))+'\n};\n')
spec.append((src/'private_walks.cpp','reo_handwritten',[]))
extra.append('private_walks.cpp')
with ThreadPoolExecutor(2) as pool:
    for source,obj,target in pool.map(compile_one,spec):
        if source in extra:link.insert(1,str(obj))
        else:replace(source,obj,target)
link.append('-lSceGxm_stub')
link.remove('-lpthread')
link.insert(1,'-pthread')
link[link.index('-o')+1]=str(out/'retail')
print('Link retail with existing build/game/libretail_game.a',flush=True)
sp.run(link,cwd=arm,check=True)
for cmd in [['vita-elf-create','retail','retail.velf'],['vita-make-fself','-c','-s','retail.velf','eboot.bin'],['vita-mksfoex','-s','APP_VER=00.17','-s','TITLE_ID=REOXRT001','REO X-B02 Retail','param.sfo'],['vita-pack-vpk','-s','param.sfo','-b','eboot.bin','REO-X-B02-00.17.vpk']]:
    print(*cmd,flush=True)
    sp.run([sdk/cmd[0],*cmd[1:]],cwd=out,check=True)
