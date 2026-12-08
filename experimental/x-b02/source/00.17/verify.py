from pathlib import Path
import hashlib,struct,subprocess,zipfile
d=Path(__file__).resolve().parent
vpk=d/'REO-X-B02-00.17.vpk'
with zipfile.ZipFile(vpk) as z:
    assert set(z.namelist())=={'sce_sys/param.sfo','eboot.bin'}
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
    assert fields[b'APP_VER']==b'00.17' and fields[b'TITLE_ID']==b'REOXRT001'
nm=d.parents[1]/'toolchain/vitasdk/bin/arm-vita-eabi-nm'
symbols=subprocess.check_output([nm,'-C',d/'retail'],text=True)
for f in ['xbInstallMovieBoot(', 'xbInstallCardBoot(', 'xbNoSaveBoot(', 'xbRasterScene(', 'xbRasterReport(', 'xbBindQuad(','xbBindTextureHotpaths(','xbPublishedPresent(','xbGpuPresent(','xbPerfReport(',
          'reo_vu_whole_registered_generated::defaultProgramTable(','reo_vu_specialized_generated::programTable(',
          'reoRegisterNativeGeometryPrograms(','sceGxmDraw','xbHwDraw(', 'xbGameplayTick(', 'xbSimulationStep(', 'sceGxmDepthStencilSurfaceInit','sceGxmDepthStencilSurfaceSetForceLoadMode','sub_0015EDC8_0x15edc8(']:
    assert f in symbols,f
shaders=next((d.parents[1]/'build').glob('shacc-full.*/compiled-gxp'))
binary=(d/'retail').read_bytes()
assert binary[:4]==b'\x7fELF' and struct.unpack_from('<H',binary,18)[0]==40
for name in ['present_v','present_f','copy_f','tfx_v','tfx_source_direct_modulate_f','tfx_f','tfx_psm16_f','tfx_gs_blend_f']:
    shader=(shaders/('vitasx2_'+name+'.gxp')).read_bytes()
    assert shader[:3]==b'GXP' and shader in binary,name
for marker in [b'retail-boot-xb02-00.17.txt',b'GPU early qualification dispatch',b'TFX native GS blend/Z',
               b'GPU qualification retrying solid',b'retrying destination import',b'FRONT inclusive calls/us',
               b'XB14 previous batch limits',b'XB15 heap prefixes',b'XB15 multi-packet groups',b'XB15 resident qualification',b'XB15 interval committed',b'ordered software replay',b'XB15 texture hits/uploads']:
    assert marker in binary,marker
baseline=d.parent/'00.07/REO-X-B02-00.07.vpk'
assert hashlib.sha256(baseline.read_bytes()).hexdigest()=='f807aaaa81b671750f20025b6af48bcede96cc4202e96e57cfb31b7c7a758130'
assert hashlib.sha256((d.parent/'00.08/REO-X-B02-00.08.vpk').read_bytes()).hexdigest()=='287c2840d01e927c070e739a70995b7d3e36a1bae1f036d050da480eb38627e0'
assert hashlib.sha256((d.parent/'00.09/REO-X-B02-00.09.vpk').read_bytes()).hexdigest()=='c0abdc36223256f4ddea1ef27485257ff9eb2f1726a6aa14e7b69d819ed4f3dc'
assert hashlib.sha256((d.parent/'00.10/REO-X-B02-00.10.vpk').read_bytes()).hexdigest()=='b3fa17e73561e2937b677a294015bc54b9f6e8899ff7746a3b043db1e8d2db1c'
assert hashlib.sha256((d.parent/'00.11/REO-X-B02-00.11.vpk').read_bytes()).hexdigest()=='7560b3e4bfa3cdd0006e928a9e940f95df08dd9319701ed7a1894985ae2d8abb'
assert all(x in symbols for x in ['xbPadGuestRead(', 'sceCtrlPeekBufferPositive', 'reo::Input::update()'])
assert hashlib.sha256((d.parent/'00.12/REO-X-B02-00.12.vpk').read_bytes()).hexdigest()=='229659192e125953520aafa7d6e63b748e713c6116fd1d8d17574d800fd211cb'
assert all(x in symbols for x in ['xbInstallWalks(', 'xbTriangleScene(', 'xbGeometryReport('])
assert hashlib.sha256((d.parent/'00.13/REO-X-B02-00.13.vpk').read_bytes()).hexdigest()=='ef4ca0b1e350bc4c53f938084b284277fd1645d1e9697aa5522754f70198172b'
assert all(x in symbols for x in ['xbEarlyGpuQualification(', 'xbQualifyHardware('])
assert hashlib.sha256((d.parent/'00.14/REO-X-B02-00.14.vpk').read_bytes()).hexdigest()=='863ffff8a94a98eb1e44af47e927c1587ca50fc2c992835989c66eb3b0368583'
assert hashlib.sha256((d.parent/'00.15/REO-X-B02-00.15.vpk').read_bytes()).hexdigest()=='200a7edd9f9fae7f366774ee982ae079d2337f82262eee365e490cc9f834a98c'
for m in (b'XB16 store',b'XB16 replay',b'XB16 direct',b'XB16 CPU boundary'):
    assert m in binary,m
assert hashlib.sha256((d.parent/'00.16/REO-X-B02-00.16.vpk').read_bytes()).hexdigest()=='c0498a17375e94abb192595b6536aebe019fe3a1a700a676d08cf367f9f8711d'
for f in ['xbLauncher()', 'xbBindGate(', 'scePowerGetArmClockFrequency','xbQueueReport()','sceKernelChangeThreadCpuAffinityMask','psvDebugScreenFinish']:
    assert f in symbols,f
msg=f'{vpk.resolve()}\n{vpk.stat().st_size} bytes\nSHA256 {hashlib.sha256(vpk.read_bytes()).hexdigest()}\nVerified package CRCs, embedded SELF, version, title ID ARM ELF and symbols, eight byte-identical local GXP payloads, versioned log and 00.07 through 00.16 baseline hashes.\n'
print(msg);(d/'logs/verified.txt').write_text(msg)
