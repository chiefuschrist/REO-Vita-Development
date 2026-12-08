from pathlib import Path
import sys,json,hashlib
src=Path(__file__).resolve().parent
kit=Path(sys.argv[1]).resolve()
def sha(b):return hashlib.sha256(b).hexdigest()
for path in sorted((src/'checkpoint-recipes').glob('00.*/src/**/*.json')):
    r=json.loads(path.read_text())
    out=kit/path.relative_to(src/'checkpoint-recipes').with_suffix('')
    if out.is_file() and sha(out.read_bytes())==r['sha256']:continue
    base=(kit/r['base']).read_bytes()
    if sha(base)!=r['baseSHA256']:raise ValueError(str(path)+' base mismatch')
    if r.get("baseTransform") == "CRLF-to-LF":
        base=base.replace(b"\r\n",b"\n")
    elif "baseTransform" in r:
        raise ValueError(str(path)+" unknown base transform")
    lines=base.splitlines(True)
    for a,b,text in reversed(r['edits']):lines[a:b]=[text.encode()]
    data=b''.join(lines)
    if sha(data)!=r['sha256']:raise ValueError(str(path)+' result mismatch')
    out.parent.mkdir(parents=True,exist_ok=True)
    out.write_bytes(data)
