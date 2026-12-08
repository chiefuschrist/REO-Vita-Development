"""Check the configured incremental toolchain and link objects without publishing host paths."""
import hashlib,json,shlex,sys
from pathlib import Path
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def inventory(kit):
    arm=kit/'build/arm'
    words=shlex.split((arm/'CMakeFiles/retail.dir/link.txt').read_text())
    sdk=kit.parent/'toolchain/vitasdk/bin'
    tools=['arm-vita-eabi-g++','arm-vita-eabi-ld','vita-elf-create','vita-make-fself','vita-mksfoex','vita-pack-vpk']
    return {'sdk':{n:sha(sdk/n) for n in tools},'baseLinkObjectsInOrder':[[Path(w).name,sha(arm/w)] for w in words if w.endswith('.obj')]}
if __name__=='__main__':
    if inventory(Path(sys.argv[1]))!=json.loads(Path(__file__).with_name('configured-kit.json').read_text()):
        raise SystemExit('Configured toolchain or base object list differs')
    print('Configured toolchain and base link objects match')
