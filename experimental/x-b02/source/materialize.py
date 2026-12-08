"""Usage: python3 materialize.py /path/to/private/X-B02 /new/private/directory"""
from check_kit import inventory
import hashlib
import json
import shutil
import sys
from pathlib import Path
share=Path(__file__).resolve().parent
kit=Path(sys.argv[1]).resolve()
dest=Path(sys.argv[2]).resolve()
if dest.exists() or dest.is_relative_to(kit) or dest.is_relative_to(share):
    raise SystemExit("Supply a new directory outside the reference kit and checkout")
def digest(p):return hashlib.sha256(p.read_bytes()).hexdigest()
if inventory(kit)!=json.loads((share/"configured-kit.json").read_text()):raise SystemExit("Configured kit mismatch")
pins=json.loads((share/'local-inputs.json').read_text())
for name,sha in pins.items():
    if digest(kit/name)!=sha:raise SystemExit(f"Private input differs: {name}")
work=dest/'X-B02'
work.mkdir(parents=True)
(dest/'toolchain').symlink_to(kit.parent/'toolchain',target_is_directory=True)
for name in ['build','local','upstream','imports','integration']:
    (work/name).symlink_to(kit/name,target_is_directory=True)
for version in ['00.04','00.05','00.06','00.07']:
    shutil.copytree(share/version,work/version)
for name in pins:
    if name.startswith('00.'):
        p=work/name;p.parent.mkdir(parents=True,exist_ok=True);shutil.copyfile(kit/name,p)
for name,rule in json.loads((share/'edits.json').read_text()).items():
    base=work/rule['base']
    if digest(base)!=rule['baseSha256']:raise ValueError(rule['base'])
    lines=base.read_text().splitlines(True)
    for i,j,added in reversed(rule['edits']):lines[i:j]=added
    path=work/name;path.parent.mkdir(parents=True,exist_ok=True)
    raw=''.join(lines).encode()
    if hashlib.sha256(raw).hexdigest()!=rule['sha256']:raw=raw.replace(b'\n',b'\r\n')
    if hashlib.sha256(raw).hexdigest()!=rule['sha256']:raise ValueError(name)
    path.write_bytes(raw)
(work/"00.07/logs").mkdir(exist_ok=True)
print(work)
