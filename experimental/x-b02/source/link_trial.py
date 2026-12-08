from pathlib import Path
import shlex,subprocess
root=Path(__file__).resolve().parent
arm=root/'build/arm'
args=shlex.split((arm/'CMakeFiles/retail.dir/link.txt').read_text())
archive=next(i for i,x in enumerate(args) if x.endswith('libretail_game.a'))
args[archive:archive+1]=[str(x.resolve()) for path,pattern in [
    (root.parent.parent/'REO-Vita/build/retail-arm-full','*.obj'),
    (root/'build/game','*.cpp.o')] for x in path.rglob(pattern)]
args[args.index('-o')+1]=str(root/'build/incomplete-link.elf')
subprocess.run(args,cwd=arm,check=True)
