"""Verify the integrated package against the local linked outputs and pinned private inputs."""
from pathlib import Path
import hashlib, struct, subprocess, zipfile
d=Path(__file__).resolve().parent
vpk=d/'REO-X-C01-00.01.vpk'
with zipfile.ZipFile(vpk) as z:
 assert sorted(z.namelist())==['eboot.bin','sce_sys/param.sfo'] and z.testzip() is None
 assert z.read('eboot.bin')==(d/'eboot.bin').read_bytes()
 s=z.read('sce_sys/param.sfo')
 assert s==(d/'param.sfo').read_bytes()
 magic,ver,keys,values,n=struct.unpack_from('<5I',s)
 fields={}
 for i in range(n):
  key,fmt,size,cap,off=struct.unpack_from('<HHIII',s,20+i*16)
  fields[s[keys+key:].split(b'\0')[0]]=s[values+off:values+off+size].rstrip(b'\0')
 assert (fields[b'TITLE_ID'],fields[b'APP_VER'],fields[b'TITLE'])==(b'REOXNR001',b'00.01',b'REO X-C01 Native')
nm=d.parent/'toolchain/vitasdk/bin/arm-vita-eabi-nm'
symbols=subprocess.check_output([nm,'-C',d/'retail'],text=True)
for f in ['xcAppendMeshTriangle(', 'reoRegisterNativeGeometryPrograms(', 'sceGxmDraw', 'sceCtrlPeekBufferPositive','xbGameplayTick(', 'xbSimulationStep(', 'xbBindGate(', 'xbEarlyGpuQualification(', 'xbInstallMovieBoot(', 'xbInstallCardBoot(', 'xbPadGuestRead(', 'xbInstallWalks(', 'xbPublishedPresent(','xbLauncher()']:
 assert f in symbols,f
binary=(d/'retail').read_bytes()
assert binary[:4]==b'\x7fELF' and struct.unpack_from('<H',binary,18)[0]==40
for marker in [b'ux0:data/REOXNR001/logs/retail-xc01-00.01.txt',b'ux0:data/REOXRT001/file2/data',b'XC01 TFX accepted bridge/packet',b'Native mesh GXM',b'XB15 resident qualification',b'XC01 model buffers']:
 assert marker in binary,marker
shaders=next((d.parent/'build').glob('shacc-full.*/compiled-gxp'))
for name in ['present_v','present_f','copy_f','tfx_v','tfx_source_direct_modulate_f','tfx_f','tfx_psm16_f','tfx_gs_blend_f']:
 assert (shaders/f'vitasx2_{name}.gxp').read_bytes() in binary,name
base=d.parent/'X-B02/00.17/REO-X-B02-00.17.vpk'
assert hashlib.sha256(base.read_bytes()).hexdigest()=='69ddcaae7edcb1e93e7e51942b65455aff7db6c5ebd522dde8467b66c9484d60'
msg=f'{vpk}\n{vpk.stat().st_size} bytes\nSHA256 {hashlib.sha256(vpk.read_bytes()).hexdigest()}\nCRC, SELF identity, SFO, ARM ELF, renderer/controller/boot symbols, eight shader payloads and historical 00.17 hash verified.'
print(msg)
(d/'logs/verified.txt').write_text(msg+'\n')
