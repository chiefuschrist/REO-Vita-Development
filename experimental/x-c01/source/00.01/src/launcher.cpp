#include "options.h"
#include "session.h"
#include "retail_boot_trace.h"
#include "debugScreen.h"
#include <psp2/ctrl.h>
#include <psp2/display.h>
#include <psp2/io/stat.h>
#include <psp2/kernel/threadmgr.h>
#include <psp2/kernel/cpu.h>
#include <psp2/power.h>
#include <algorithm>
#include <array>
#include <cstdio>
#include <cstring>
using namespace options;
namespace {
constexpr char configPath[]="ux0:data/REOXNR001/launcher-v1.cfg";
constexpr char tempPath[]="ux0:data/REOXNR001/launcher-v1.tmp";
constexpr char backupPath[]="ux0:data/REOXNR001/launcher-v1.bak";
using Label=std::array<char,17>;
std::array<Label,3> slots{Label{"Daily"},Label{"Benchmark"},Label{"Replay-lab"}};
constexpr char alphabet[]="ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";

constexpr const char* flags[]={"native-mesh","fast-geometry","gxm-geometry","gxm-resident","gpu-first","low-cost","gxm-qualify","gxm-probe-only","capture-gs","replay-gs","runtime-ceiling","direct-display","fast-boot","fast-load","no-save-boot","skip-intro-movie","resident-fills","cpu-sprites","sprite-reference","cache4","cache16","coarse-texture","defer-gs-pace","perf-mode"};
bool fileFlag(const char* name){char path[128];snprintf(path,sizeof path,"ux0:data/REOXNR001/%s.flag",name);if(auto* f=fopen(path,"rb")){fclose(f);return true;}return false;}
Values effective{};
struct Profile {Values value{};int qualify=0;};
std::array<Profile,3> presets;
bool frozen=false;
constexpr const char* extraFlags[]={"gxm-raster","gxm-present","serial-targets","auto-title-start","legacy-dispatch","legacy-present","original-vu","original-quad","original-hotpaths"};
std::array<bool,std::size(flags)> resolved;
std::array<bool,std::size(extraFlags)> extras;

int slot=0;bool legacy=true,recovery=false,qual=true;
bool readProfiles(const char* path){
 FILE* f=fopen(path,"rb");if(!f)return false;
 int v=0,s=0;std::array<Profile,3> data{};auto names=slots;unsigned index=0;
 bool ok=fscanf(f,"XBOPTIONS %d %d",&v,&s)==2 && v==1 && s>=0 && s<3;
 for(auto& p:data){auto& name=names[index++];ok=ok && fscanf(f,"%16s%d",name.data(),&p.qualify)==2 && strspn(name.data(),alphabet)==strlen(name.data()) && (p.qualify==0||p.qualify==1);
 for(auto& item:p.value)ok=ok && fscanf(f,"%d",&item)==1;
 ok=ok && !invalid(p.value);}
 char extra;ok=ok && fscanf(f," %c",&extra)==EOF;fclose(f);
 if(ok){slot=s;presets=data;slots=names;}return ok;
}
bool saveProfiles(){
 FILE* f=fopen(tempPath,"wb");if(!f)return false;
 bool ok=fprintf(f,"XBOPTIONS 1 %d\n",slot)>0;
 unsigned index=0;for(auto& p:presets){ok=ok && fprintf(f,"%s %d",slots[index++].data(),p.qualify)>0;for(int value:p.value)ok=ok && fprintf(f," %d",value)>0;ok=ok && fputc('\n',f)!=EOF;}
 if(fclose(f)||!ok)return false;
 bool prior=false;if(FILE* old=fopen(configPath,"rb")){fclose(old);prior=true;}
 if(prior){remove(backupPath);if(rename(configPath,backupPath)!=0)return false;}
 if(rename(tempPath,configPath)==0)return true;
 if(prior)rename(backupPath,configPath);
 return false;
}
Values fromFlags(){
 Values v{};v[Renderer]=fileFlag("gpu-first")?(fileFlag("low-cost")?5:4):fileFlag("gxm-resident")?3:fileFlag("gxm-geometry")?2:fileFlag("fast-geometry")?1:0;
 if(fileFlag("native-mesh"))v[Renderer]=6;
 v[Load]=fileFlag("fast-load");v[Boot]=fileFlag("fast-boot");v[Intro]=fileFlag("skip-intro-movie");v[Card]=fileFlag("no-save-boot");
 v[Sprites]=fileFlag("sprite-reference")?2:fileFlag("resident-fills")&&!fileFlag("cpu-sprites");v[Direct]=fileFlag("direct-display");
 v[Cache]=fileFlag("cache16")?2:fileFlag("cache4");v[Quality]=fileFlag("coarse-texture");v[Pace]=fileFlag("defer-gs-pace");
 v[Task]=fileFlag("gxm-probe-only")?1:fileFlag("replay-gs")?3:fileFlag("capture-gs")?2:fileFlag("runtime-ceiling")?4:0;
 v[Logging]=fileFlag("minimal-log")?0:fileFlag("perf-mode")?1:2;return v;
}
int clocks[4]{},expected[4]{},seen[4]{};bool changed[4]{};
using Get=int(*)();using Set=int(*)(int);
Get clockRead[]={scePowerGetArmClockFrequency,scePowerGetGpuClockFrequency,scePowerGetBusClockFrequency,scePowerGetGpuXbarClockFrequency};
Set sets[]={scePowerSetArmClockFrequency,scePowerSetGpuClockFrequency,scePowerSetBusClockFrequency,scePowerSetGpuXbarClockFrequency};
void showClock(const char* what,int i,int original,int req,int rc,int value){char msg[156];snprintf(msg,sizeof msg,"XB17 clocks %s %s initial=%d requested=%d rc=%08x reportedMHz=%d",what,fields[Arm+i].label,original,req,unsigned(rc),value);reoRetailMark(msg);}
}
bool xbSessionFlag(const char* n){
 if(frozen){
  for(unsigned i=0;i<resolved.size();++i)if(!strcmp(n,flags[i]))return resolved[i];
  for(unsigned i=0;i<extras.size();++i)if(!strcmp(n,extraFlags[i]))return extras[i];
 }
 if(!legacy && std::find_if(std::begin(flags),std::end(flags),[&](const char* k){return !strcmp(n,k);})!=std::end(flags))return selected(effective,n,qual);
 if(recovery)return false;
 return fileFlag(n);
}
void freeze(){
 for(unsigned i=0;i<resolved.size();++i)resolved[i]=xbSessionFlag(flags[i]);
 for(unsigned i=0;i<extras.size();++i)extras[i]=!recovery && fileFlag(extraFlags[i]) &&
   (legacy || (strcmp(extraFlags[i],"gxm-raster") && strcmp(extraFlags[i],"gxm-present")));
 frozen=true;
}
int xbLogLevel(){return effective[Logging];}
bool xbLauncher(){
 sceIoMkdir("ux0:data/REOXNR001",0777);
 auto original=fromFlags();qual=fileFlag("gxm-qualify");for(auto& p:presets)p={invalid(original)?Values{}:original,qual};
 SceCtrlData pad{};sceCtrlPeekBufferPositive(0,&pad,1);
 recovery=(pad.buttons&(SCE_CTRL_LTRIGGER|SCE_CTRL_RTRIGGER))==(SCE_CTRL_LTRIGGER|SCE_CTRL_RTRIGGER)||fileFlag("launcher-recovery");
 bool saved=!recovery && (readProfiles(configPath)||readProfiles(backupPath));
 bool external=fileFlag("launcher-legacy");
 legacy=!saved||external;effective=legacy?original:presets[slot].value;if(!legacy)qual=presets[slot].qualify;
 if(recovery){effective={};effective[Logging]=1;qual=false;legacy=false;}
 auto conflict=[&]()->const char*{
   if(!legacy)return invalid(effective);
   const unsigned tests=unsigned(fileFlag("gxm-probe-only"))+fileFlag("capture-gs")+
                        fileFlag("replay-gs")+fileFlag("runtime-ceiling");
   if((fileFlag("native-mesh") && (!fileFlag("gpu-first") || fileFlag("low-cost"))) || tests>1 || (fileFlag("cache4")&&fileFlag("cache16")) ||
       (fileFlag("low-cost")&&!fileFlag("gpu-first")) ||
       (fileFlag("gpu-first")&&!fileFlag("gxm-resident")) || (fileFlag("gxm-resident")&&!fileFlag("gxm-geometry")))
       return "Conflicting external flags. Edit a launcher setting or use recovery.";
   return invalid(effective);
 };
 if(!recovery && fileFlag("launcher-skip")){if(auto reason=conflict()){reoRetailMark(reason);return false;}freeze();return true;}
 if(psvDebugScreenInit()<0)return false;
 int row=0,cursor=0;bool renaming=false;Label draft{};bool redraw=true;const char* status=recovery?"Recovery: safe session, stored presets preserved.":"";
 unsigned last=pad.buttons;
 for(;;){
  if(redraw){
   if(renaming){
    psvDebugScreenPrintf("\033[2J\033[HName preset: %s\n             %*s^\nLeft/right position, up/down letter. Triangle trim, X accept, Circle cancel.\n",draft.data(),cursor,"");
   }else{
   psvDebugScreenPrintf("\033[2J\033[HREO File 2   |   X-C01 00.01\n\n");
   psvDebugScreenPrintf("%c Preset         %-13s  %s\n",row==0?'>':' ',slots[slot].data(),legacy?"Legacy flags":"Launcher");
   for(int i=0;i<Count;++i)psvDebugScreenPrintf("%c %-18s %s\n",row==i+1?'>':' ',fields[i].label,fields[i].choices[effective[i]]);
   psvDebugScreenPrintf("%c %-18s %s\n",row==Count+1?'>':' ',"Early GPU probe",qual?"On":"Off");
   psvDebugScreenPrintf("\nD-pad select/change   X launch   Square save   Triangle reset   Select name\n%s\n",status);}
   redraw=false;
  }
  sceDisplayWaitVblankStart();if(sceCtrlPeekBufferPositive(0,&pad,1)<=0)continue;
  unsigned edge=pad.buttons&~last;last=pad.buttons;if(!edge)continue;redraw=true;
  if(renaming){
   int length=strlen(draft.data());
   if(edge&SCE_CTRL_LEFT)cursor=std::max(0,cursor-1);
   if(edge&SCE_CTRL_RIGHT)cursor=std::min(std::min(15,length),cursor+1);
   if(edge&(SCE_CTRL_UP|SCE_CTRL_DOWN)){
    int k=draft[cursor]?int(strchr(alphabet,draft[cursor])-alphabet):0;
    draft[cursor]=alphabet[(k+((edge&SCE_CTRL_UP)?1:63))%64];
   }
   if((edge&SCE_CTRL_TRIANGLE) && cursor>0)draft[cursor]=0;
   if(edge&SCE_CTRL_CROSS){slots[slot]=draft;renaming=false;status="Name changed. Square saves.";}
   if(edge&SCE_CTRL_CIRCLE)renaming=false;
   continue;
  }
  if(edge&SCE_CTRL_SELECT){draft=slots[slot];cursor=0;renaming=true;continue;}
  if(edge&SCE_CTRL_UP)row=(row+Count+1)%(Count+2);
  if(edge&SCE_CTRL_DOWN)row=(row+1)%(Count+2);
  int delta=(edge&SCE_CTRL_RIGHT)?1:(edge&SCE_CTRL_LEFT)?-1:0;
  if(delta){legacy=false;if(!row){slot=(slot+delta+3)%3;effective=presets[slot].value;qual=presets[slot].qualify;}
   else if(row==Count+1)qual=!qual;else{auto i=row-1;effective[i]=(effective[i]+fields[i].count+delta)%fields[i].count;}status="";}
  if(edge&SCE_CTRL_TRIANGLE){effective=recovery?Values{}:original;qual=!recovery && fileFlag("gxm-qualify");legacy=!recovery;status="Session reset. Square saves.";}
  if(edge&(SCE_CTRL_SQUARE|SCE_CTRL_CROSS)){
   if(auto issue=conflict()){status=issue;continue;}
   if(edge&SCE_CTRL_SQUARE){presets[slot]={effective,qual};status=saveProfiles()?"Preset saved":"Preset save failed";continue;}
   break;
  }
 }
 sceDisplayWaitVblankStart();int finish=psvDebugScreenFinish();if(finish<0)return false;freeze();return true;
}
void xbPowerStart(){
 char line[400];int pos=snprintf(line,sizeof line,"XB17 config schema=1 source=%s preset=%s recovery=%d",legacy?"flags":"launcher",slots[slot].data(),recovery);
 for(int i=0;i<Count;++i)pos+=snprintf(line+pos,sizeof(line)-pos," %s=%d",fields[i].label,effective[i]);
 reoRetailMark(line);
 const int req[]={effective[Arm]==1?444:0,effective[Gpu]?222:0,effective[Bus]?222:0,effective[Xbar]?166:0};
 for(int i=0;i<4;++i){clocks[i]=clockRead[i]();int rc=0;
  if(req[i] && clocks[i]<=0)rc=-1;
  if(req[i] && clocks[i]>0 && clocks[i]!=req[i]){rc=sets[i](req[i]);changed[i]=rc>=0;}
  expected[i]=seen[i]=clockRead[i]();showClock("start",i,clocks[i],req[i],rc,seen[i]);
  if(req[i] && (rc<0 || seen[i]!=req[i]))reoRetailMark("XB17 clock request unavailable or overridden; use reported MHz in comparisons");}
 if(effective[Arm]==2)reoRetailMark(seen[0]==500?"XB17 external 500 reported":"XB17 external 500 unavailable; retaining system clock");
}
void xbPowerReport(){
 for(int i=0;i<4;++i){auto v=clockRead[i]();if(v!=seen[i]){showClock("external change",i,clocks[i],expected[i],0,v);seen[i]=v;}}
 char s[120];snprintf(s,sizeof s,"XB17 battery pct/mV/tempRaw/charging=%d/%d/%d/%d",scePowerGetBatteryLifePercent(),scePowerGetBatteryVolt(),scePowerGetBatteryTemp(),scePowerIsBatteryCharging());reoRetailMark(s);
}
void xbPowerRestore(){for(int i=3;i>=0;--i)if(changed[i]){int rc=sets[i](clocks[i]);showClock("restore",i,clocks[i],clocks[i],rc,clockRead[i]());changed[i]=false;}}
void xbAssignRole(unsigned role){
 const int id=sceKernelGetThreadId();SceKernelThreadInfo info{};info.size=sizeof info;
 int before=sceKernelGetThreadCpuAffinityMask(id),requested=0,rc=0,fallback=0;
 if(effective[Affinity]){
  const int three[]={0x10000,0x20000,0x40000,0x10000,0x10000};
  requested=role==4 && effective[Affinity]==2?0x80000:three[role];
  rc=sceKernelChangeThreadCpuAffinityMask(id,requested);
  if(requested==0x80000 && (rc<0 || sceKernelGetThreadCpuAffinityMask(id)!=requested))
      fallback=sceKernelChangeThreadCpuAffinityMask(id,three[role]);
 }
 sceKernelGetThreadInfo(id,&info);char s[200];snprintf(s,sizeof s,"XB17 thread role=%u id=%x initial/request/effective=%x/%x/%x rc=%08x fallbackRc=%08x priority=%d cpu=%d",role,id,before,requested,sceKernelGetThreadCpuAffinityMask(id),rc,fallback,info.currentPriority,info.currentCpuId);reoRetailMark(s);
}
