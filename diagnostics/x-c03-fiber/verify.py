"""Inspect the local package, its SELF segments and final VELF import tables."""
import hashlib
import os
from pathlib import Path
import re
import struct
import subprocess
import zipfile
import zlib

project = Path(__file__).resolve().parent
build = project / "build/vita"
sdk = Path(os.environ["VITASDK"])
def command(*args):
    return subprocess.check_output(args, text=True)
def digest(data):
    return hashlib.sha256(data).hexdigest()

vpk = build / "X-C03-R04-PROBE.vpk"
with zipfile.ZipFile(vpk) as z:
    assert sorted(z.namelist()) == ["eboot.bin", "sce_sys/param.sfo"] and z.testzip() is None
    sfo, self = z.read("sce_sys/param.sfo"), z.read("eboot.bin")
assert self == (build/"eboot.bin").read_bytes() and self[:4] == b"SCE\0"
magic, _, keys, data, count = struct.unpack_from("<5I", sfo)
assert magic == 0x46535000
fields = {}
for i in range(count):
    key, _, n, _, off = struct.unpack_from("<HHIII", sfo, 20+16*i)
    fields[sfo[keys+key:].split(b"\0",1)[0].decode()] = sfo[data+off:data+off+n].rstrip(b"\0")
assert [fields[k] for k in ("TITLE_ID","APP_VER","TITLE")] == [b"REOFIB001",b"01.00",b"REO Fiber Qualification"]
elf=(build/"fiber_probe.velf").read_bytes()
assert elf[:6]==b"\x7fELF\x01\x01" and struct.unpack_from("<H",elf,18)[0]==40
phoff,shoff=struct.unpack_from("<II",elf,28)
phsize,phnum,shsize,shnum,stridx=struct.unpack_from("<5H",elf,42)
segments=struct.unpack_from("<Q",self,88)[0]
# vita-make-fself injects the 32-bit NID from the SHA256 of the VELF digest.
entry=struct.unpack_from("<I",elf,24)[0]
mod_nid=hashlib.sha256(hashlib.sha256(elf).digest()).digest()[:4][::-1]
for i in range(phnum):
    _,off,_,_,size,*_=struct.unpack_from("<8I",elf,phoff+i*phsize)
    start,length,compression,_=struct.unpack_from("<4Q",self,segments+i*32)
    image=self[start:start+length]
    if compression==2:image=zlib.decompress(image)
    expected=bytearray(elf[off:off+size])
    if i==entry>>30:
        pos=(entry&0x3fffffff)+0x34
        assert expected[pos:pos+4]==bytes(4)
        expected[pos:pos+4]=mod_nid
    assert image==expected,i
sections=[struct.unpack_from("<10I",elf,shoff+i*shsize) for i in range(shnum)]
strings=sections[stridx][4]
by_name={elf[strings+s[0]:].split(b"\0",1)[0].decode():s for s in sections}
def section(name):
    s=by_name[name]
    return elf[s[4]:s[4]+s[5]]
fnids=set(v[0] for v in struct.iter_unpack("<I",section(".sceFNID.rodata")))
nm=command(sdk/"bin/arm-vita-eabi-nm","-g",build/"fiber_probe")
symbols={line.split()[-1] for line in nm.splitlines() if line.split()}
for library,names,prefix in [
    ("SceFiber",["_sceFiberInitializeImpl","sceFiberFinalize","sceFiberReturnToThread","sceFiberRun"],r"_?sceFiber"),
    ("SceSysmodule",["sceSysmoduleLoadModule","sceSysmoduleUnloadModule"],r"sceSysmodule"),
]:
    assert {s for s in symbols if re.match(prefix,s)}==set(names)
    assert len(section(".text.fstubs."+library))==16*len(names)
    db=(sdk/f"share/vita-headers/db/360/{library}.yml").read_text()
    for name in names:
        nid=int(re.search(r"^\s*"+name+r": (0x[\da-fA-F]+)$",db,re.M)[1],16)
        assert nid in fnids
        print(f"{library} {name} 0x{nid:08x}")
assert not any(s.startswith("scePowerSet") for s in symbols)
for name in ["fiber_probe","fiber_probe.velf","eboot.bin",vpk.name]:
    b=(build/name).read_bytes()
    print(f"{name} {len(b)} bytes SHA256 {digest(b)}")
print(f"PASS CRC, SFO REOFIB001 01.00, ARM ELF, {phnum} SELF segments matched VELF plus verified module NID, expected final NIDs and stub counts")
