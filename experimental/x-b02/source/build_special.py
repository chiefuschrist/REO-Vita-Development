# Finish the individually compiled large functions while the unity workers run.
from pathlib import Path
code=Path('build_game.py').read_text().split('with concurrent.futures.ThreadPoolExecutor')[0]
exec(code)
for src in reversed(units):
    if src.parent != out:
        compile(src)
