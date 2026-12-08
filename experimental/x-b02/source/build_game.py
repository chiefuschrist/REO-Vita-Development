from pathlib import Path
import re, subprocess as sp, shlex, concurrent.futures, shutil, os
root=Path(__file__).resolve().parent
os.chdir(root)
main=root.parent.parent/'REO-Vita'
sdk=root.parent/'toolchain/vitasdk/bin'
prev=main/'build/retail-arm-full/CMakeFiles/retail_game.dir'
out=root/'build/game'
out.mkdir(exist_ok=True)
cfg=(prev/'flags.make').read_text()
flags=shlex.split(re.search(r'CXX_INCLUDES = (.*)',cfg)[1])+shlex.split(re.search(r'CXX_DEFINES = (.*)',cfg)[1])+['-std=gnu++20','-O1','-DNDEBUG','-mfpu=neon','-pthread','-fno-fast-math','-ffp-contract=off','-ffunction-sections','-fdata-sections','-w']
missing=[]
objects=[]
for src in sorted((prev/'Unity').glob('*.cxx')):
    obj=Path(str(src)+'.obj')
    if obj.exists(): objects.append(obj)
    else: missing.append(src)
units=[]
for i in range(0,len(missing),16):
    batch=out/f'batch{i}.cpp'
    body=''.join(f'#include "{src}"\n' for src in missing[i:i+16])
    if not batch.exists(): batch.write_text(body)
    units.append(batch)
cm=(main/'build/retail-arm-full-source/CMakeLists.txt').read_text()
for src in re.findall(r'"([^"]+\.cpp)"',cm.split('set_source_files_properties(')[1]):
    obj=prev/(src.lstrip('/')+'.obj')
    if obj.exists(): objects.append(obj)
    else: units.append(Path(src))
print('reused',len(objects),'new units',len(units),flush=True)
def compile(src):
    obj=out/(src.name+'.o')
    if not obj.exists():
        with (out/(src.name+'.log')).open('w') as log:
            sp.run([sdk/'arm-vita-eabi-g++',*flags,'-c',src,'-o',str(obj)+'.tmp'],stdout=log,stderr=log,check=True)
        Path(str(obj)+'.tmp').rename(obj)
    print(obj.name,flush=True)
    return obj
with concurrent.futures.ThreadPoolExecutor(max_workers=2) as pool:
    objects+=list(pool.map(compile,units))
sp.run([sdk/'arm-vita-eabi-ar','rcs',out/'libretail_game.a',*objects],check=True)
