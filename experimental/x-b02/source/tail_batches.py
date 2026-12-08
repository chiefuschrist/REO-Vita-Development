# A third worker compiles disjoint batches after the separate giant units finish.
from pathlib import Path
import time
while not Path('build/game/register_functions.cpp.o').is_file():
    if 'Traceback' in Path('logs/special.txt').read_text():
        raise SystemExit('See special.txt')
    time.sleep(10)
code=Path('build_game.py').read_text().split('with concurrent.futures.ThreadPoolExecutor')[0]
exec(code)
for src in reversed([s for s in units if s.parent == out][-24:]):
    if not (out/(src.name+'.log')).exists():
        compile(src)
