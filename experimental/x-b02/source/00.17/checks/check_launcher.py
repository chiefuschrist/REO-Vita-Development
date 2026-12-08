"""Use the production launcher with scripted controls and observable user-mode device calls."""
from pathlib import Path
import tempfile,subprocess
src=Path(__file__).resolve().parents[1]/'src'
with tempfile.TemporaryDirectory() as temp:
 d=Path(temp)
 for f in ['retail_boot_trace.h','debugScreen.h','psp2/ctrl.h','psp2/display.h','psp2/io/stat.h','psp2/kernel/threadmgr.h','psp2/kernel/cpu.h','psp2/power.h']:
    h=d/f;h.parent.mkdir(parents=True,exist_ok=True);h.write_text('')
 cpp=d/'test.cpp'
 cpp.write_text(r'''#include <filesystem>
#include <cstdio>
#include <cassert>
#include <string>
#include <vector>
#include <cstring>
constexpr unsigned SCE_CTRL_LTRIGGER=1,SCE_CTRL_RTRIGGER=2,SCE_CTRL_UP=4,SCE_CTRL_DOWN=8,SCE_CTRL_LEFT=16,SCE_CTRL_RIGHT=32,SCE_CTRL_CROSS=64,SCE_CTRL_CIRCLE=128,SCE_CTRL_TRIANGLE=256,SCE_CTRL_SQUARE=512,SCE_CTRL_SELECT=1024;
using uint32_t=unsigned;
struct SceCtrlData{unsigned buttons;};
std::vector<unsigned> keys;
int sceCtrlPeekBufferPositive(int,SceCtrlData* p,int){assert(!keys.empty());p->buttons=keys.front();keys.erase(keys.begin());return 1;}
int ui=0;
int psvDebugScreenInit(){++ui;return 0;}int psvDebugScreenFinish(){return --ui;}int sceDisplayWaitVblankStart(){return 0;}
int psvDebugScreenPrintf(const char*,...){return 0;}int sceIoMkdir(const char* p,int){std::filesystem::create_directories(p);return 0;}
void reoRetailMark(const char* s){puts(s);}
int hz[]={333,166,166,111},setCalls=0;
#define CLOCK(N,I) int scePowerGet##N##ClockFrequency(){return hz[I];} int scePowerSet##N##ClockFrequency(int n){++setCalls;if(I==1 && n==222)return -2;hz[I]=n;return 0;}
CLOCK(Arm,0) CLOCK(Gpu,1) CLOCK(Bus,2) CLOCK(GpuXbar,3)
int scePowerGetBatteryLifePercent(){return 71;}int scePowerGetBatteryVolt(){return 4000;}int scePowerGetBatteryTemp(){return 2900;}int scePowerIsBatteryCharging(){return 0;}
struct SceKernelThreadInfo{int size,currentPriority,currentCpuId;};int mask=0x70000,affinityCalls=0;
int sceKernelGetThreadId(){return 6;}int sceKernelGetThreadCpuAffinityMask(int){return mask;}
int sceKernelChangeThreadCpuAffinityMask(int,int m){++affinityCalls;if(m==0x80000)return -1;mask=m;return 0;}
int sceKernelGetThreadInfo(int,SceKernelThreadInfo*){return 0;}
#include "launcher.cpp"
void flag(const char* n){char path[120];snprintf(path,sizeof path,"ux0:data/REOXRT001/%s.flag",n);fclose(fopen(path,"wb"));}
int main(int argc,char** argv){
 std::filesystem::create_directories("ux0:data/REOXRT001");std::string cmd=argv[1];keys={0};
 if(cmd=="flags"){flag("gxm-geometry");flag("gxm-resident");flag("gpu-first");flag("launcher-skip");
 assert(xbLauncher() && xbSessionFlag("gpu-first"));remove("ux0:data/REOXRT001/gpu-first.flag");assert(xbSessionFlag("gpu-first"));
 xbPowerStart();xbPowerRestore();xbAssignRole(4);assert(setCalls==0 && affinityCalls==0);}
 if(cmd=="conflict"){flag("launcher-skip");flag("gxm-resident");assert(!xbLauncher());}
 if(cmd=="runconflict"){flag("launcher-skip");flag("runtime-ceiling");flag("replay-gs");assert(!xbLauncher());}
 if(cmd=="lowconflict"){flag("launcher-skip");flag("low-cost");assert(!xbLauncher());}
 if(cmd=="save"){keys={0,SCE_CTRL_DOWN,0,SCE_CTRL_RIGHT,0,SCE_CTRL_SELECT,0,SCE_CTRL_UP,0,SCE_CTRL_CROSS,0,SCE_CTRL_SQUARE,0,SCE_CTRL_CROSS};
 assert(xbLauncher() && !ui && effective[Renderer]==1 && xbSessionFlag("fast-geometry") && !strcmp(slots[0].data(),"Eaily"));
 flag("gxm-geometry");}
 if(cmd=="load"){flag("launcher-skip");assert(xbLauncher() && !legacy && xbSessionFlag("fast-geometry") && !xbSessionFlag("gxm-geometry") && !strcmp(slots[0].data(),"Eaily"));}
 if(cmd=="external"){flag("launcher-legacy");assert(xbLauncher() && legacy && xbSessionFlag("gxm-geometry"));}
 if(cmd=="recovery"){keys={3,0,SCE_CTRL_CROSS};assert(xbLauncher() && recovery && !xbSessionFlag("gxm-geometry"));}
 if(cmd=="power"){assert(xbLauncher()==false); }
 if(cmd=="matrix"){effective[Arm]=effective[Gpu]=effective[Bus]=effective[Xbar]=1;effective[Affinity]=2;
 xbPowerStart();assert(hz[0]==444 && hz[1]==166 && hz[2]==222 && hz[3]==166);xbAssignRole(4);assert(mask==0x10000 && affinityCalls==2);xbPowerRestore();assert(hz[0]==333 && hz[2]==166 && hz[3]==111);}
}
''')
 exe=d/'test'
 subprocess.run(['clang++','-std=c++20','-O2','-I'+str(d),'-I'+str(src),cpp,'-o',exe],check=True)
 for group in [['flags'],['conflict'],['runconflict'],['lowconflict'],['save','load','external','recovery'],['matrix']]:
    wd=d/group[0];wd.mkdir()
    for case in group:subprocess.run([exe,case],cwd=wd,check=True)
 print('PASS launcher preset navigation, naming, saving, reload, flag snapshot and precedence, recovery, conflict rejection, clock request/restore and unsupported core fallback (modeled device).')
