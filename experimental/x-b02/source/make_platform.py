from pathlib import Path
import re,json
s=Path('build/retail-runtime-p08b-source')
reo=next(Path('upstream/reference').glob('reo*/*'))
deps=next(Path('upstream/reference').glob('*Dependency*'))
rt=deps/'PS2Recomp/ps2xRuntime'
fm=json.loads(Path('integration/retail-runtime/sources.json').read_text())
src='\n'.join((d/k).read_text() for t,d in [('reo',reo),('core',rt)] for k in fm[t])
src+='\n'.join(p.read_text() for p in rt.glob('src/lib/**/*.h'))
h=(deps/'raylib/src/raylib.h').read_text()
body=['#include "raylib.h"','#include <psp2/ctrl.h>','#include <psp2/kernel/processmgr.h>']
special={'GetTime':'return sceKernelGetProcessTimeWide()/1000000.0;', 'GetScreenWidth':'return 960;', 'GetRenderWidth':'return 960;', 'GetScreenHeight':'return 544;', 'GetRenderHeight':'return 544;', 'IsGamepadAvailable':'return gamepad==0;', 'IsGamepadButtonDown':'''SceCtrlData p{}; if (gamepad!=0 || sceCtrlPeekBufferPositive(0,&p,1)<=0) return false;
  switch(button) {'''+''.join(f'\n    case GAMEPAD_BUTTON_{k}: return (p.buttons & SCE_CTRL_{v})!=0;' for k,v in zip('LEFT_FACE_UP LEFT_FACE_DOWN LEFT_FACE_LEFT LEFT_FACE_RIGHT RIGHT_FACE_DOWN RIGHT_FACE_RIGHT RIGHT_FACE_LEFT RIGHT_FACE_UP LEFT_TRIGGER_1 RIGHT_TRIGGER_1 MIDDLE_RIGHT MIDDLE_LEFT'.split(),'UP DOWN LEFT RIGHT CROSS CIRCLE SQUARE TRIANGLE LTRIGGER RTRIGGER START SELECT'.split()))+'\n    default: return false; }','GetGamepadAxisMovement':'''SceCtrlData p{}; sceCtrlSetSamplingMode(SCE_CTRL_MODE_ANALOG); if (gamepad!=0 || sceCtrlPeekBufferPositive(0,&p,1)<=0) return 0;
  switch(axis) {case GAMEPAD_AXIS_LEFT_X:return (p.lx-128)/128.f; case GAMEPAD_AXIS_LEFT_Y:return (p.ly-128)/128.f; case GAMEPAD_AXIS_RIGHT_X:return (p.rx-128)/128.f; case GAMEPAD_AXIS_RIGHT_Y:return (p.ry-128)/128.f; default:return 0;}'''}
for ret,name,args in re.findall(r'^RLAPI\s+([\w\s*]+?)\b(\w+)\(([^;\n]*)\);',h,re.M):
    if not re.search(r'\b'+name+r'\s*\(',src): continue
    body.append(f'{ret}{name}({args}) {{ '+special.get(name,'' if ret.strip()=='void' else 'return {};')+' }')
(s/'platform.cpp').write_text('\n'.join(body)+'\n')
