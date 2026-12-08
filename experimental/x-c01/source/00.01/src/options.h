#pragma once
#include <array>
#include <cstring>
#include <cstdio>
namespace options {
enum Key { Renderer,Load,Boot,Intro,Card,Sprites,Direct,Cache,Quality,Pace,Affinity,Task,Logging,Arm,Gpu,Bus,Xbar,Count };
struct Field{const char* label;const char* choices[8];int count;};
constexpr Field fields[]={
 {"Renderer",{"CPU triangle reference","Fast CPU","Synchronized GXM","Resident GXM","GPU first","Low cost GPU","Native mesh GXM"},7},
 {"Fast load",{"Off","On"},2},{"Fast boot",{"Off","On"},2},{"Opening skip",{"Off","On"},2},{"No save boot",{"Off","On"},2},
 {"Sprites",{"CPU native","Join eligible GPU fills","CPU reference"},3},{"Direct GPU display",{"Off","On"},2},
 {"GPU texture cache",{"Automatic","4 MiB","16 MiB"},3},{"Texture quality",{"Retail","Coarse"},2},
 {"Producer pacing",{"Original enqueue","Defer to safe boundary"},2},{"Affinity",{"System","Three core split","Four core request"},3},
 {"Run",{"Retail","Qualify only","Capture gameplay","Replay capture","Triangle suppression diagnostic"},5},
 {"Logging",{"Minimal","Performance","Detailed"},3},{"CPU MHz",{"System","444","External 500 observe"},3},
 {"GPU MHz",{"System","222"},2},{"Bus MHz",{"System","222"},2},{"XBAR MHz",{"System","166"},2}};
using Values=std::array<int,Count>;
inline const char* invalid(const Values& v){
 for(int i=0;i<Count;++i)if(v[i]<0||v[i]>=fields[i].count)return "Invalid preset value";
 if(v[Renderer]<4 && (v[Direct]||v[Sprites]==1))return "Direct display and resident fills require GPU first";
 if(v[Renderer]<3 && (v[Task]==2 || v[Cache]))return "Capture or explicit cache size requires resident GXM";
 if(v[Renderer]<2 && v[Task]==1)return "Qualification requires a GPU renderer";
 return nullptr;
}
inline bool selected(const Values& v,const char* name,bool qualify){
 auto eq=[&](const char* n){return !strcmp(name,n);};
 if(eq("native-mesh"))return v[Renderer]==6;
 if(eq("fast-geometry"))return v[Renderer]>=1;
 if(eq("gxm-geometry"))return v[Renderer]>=2;
 if(eq("gxm-resident"))return v[Renderer]>=3;
 if(eq("gpu-first"))return v[Renderer]>=4;
 if(eq("low-cost"))return v[Renderer]==5;
 if(eq("gxm-qualify"))return (qualify && v[Renderer]>=2)||v[Task]==1;
 if(eq("gxm-probe-only"))return v[Task]==1;
 if(eq("capture-gs"))return v[Task]==2;
 if(eq("replay-gs"))return v[Task]==3;
 if(eq("runtime-ceiling"))return v[Task]==4;
 if(eq("direct-display"))return v[Direct];
 if(eq("fast-boot"))return v[Boot];
 if(eq("fast-load"))return v[Load];
 if(eq("no-save-boot"))return v[Card];
 if(eq("skip-intro-movie"))return v[Intro];
 if(eq("resident-fills"))return v[Sprites]==1;
 if(eq("cpu-sprites"))return v[Sprites]!=1;
 if(eq("sprite-reference"))return v[Sprites]==2;
 if(eq("cache4"))return v[Cache]==1;
 if(eq("cache16"))return v[Cache]==2;
 if(eq("coarse-texture"))return v[Quality] || v[Renderer]==5;
 if(eq("defer-gs-pace"))return v[Pace];
 if(eq("perf-mode"))return v[Logging]!=2;
 return false;
}
}
