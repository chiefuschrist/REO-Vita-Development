from pathlib import Path
import hashlib,struct,subprocess,zipfile
d=Path(__file__).resolve().parent
vpk=d/'REO-X-B02-00.07.vpk'
with zipfile.ZipFile(vpk) as z:
    assert z.testzip() is None
    assert z.read('eboot.bin')==(d/'eboot.bin').read_bytes()
    s=z.read('sce_sys/param.sfo')
    assert s==(d/'param.sfo').read_bytes()
    _,_,keys,values,n=struct.unpack_from('<5I',s)
    fields={}
    for i in range(n):
        key,fmt,size,cap,off=struct.unpack_from('<HHIII',s,20+i*16)
        name=s[keys+key:].split(b'\0')[0]
        fields[name]=s[values+off:values+off+size].rstrip(b'\0')
    assert fields[b'APP_VER']==b'00.07' and fields[b'TITLE_ID']==b'REOXRT001'
nm=d.parents[1]/'toolchain/vitasdk/bin/arm-vita-eabi-nm'
symbols=subprocess.check_output([nm,'-C',d/'retail'],text=True)
for f in ['xbBindQuad(','xbBindTextureHotpaths(','xbPublishedPresent(','xbGpuPresent(','xbPerfReport(',
          'reo_vu_whole_registered_generated::defaultProgramTable(','reo_vu_specialized_generated::programTable(',
          'reoRegisterNativeGeometryPrograms(','sceGxmDraw','sub_0015EDC8_0x15edc8(']:
    assert f in symbols,f
msg=f'{vpk.resolve()}\n{vpk.stat().st_size} bytes\nSHA256 {hashlib.sha256(vpk.read_bytes()).hexdigest()}\nVerified package CRCs, embedded SELF, version, title ID and linked ARM symbols.\n'
print(msg);(d/'logs/verified.txt').write_text(msg)
