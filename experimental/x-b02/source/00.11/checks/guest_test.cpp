#include "Common.h"
#include "movie_boot.h"
#include "card_boot.h"
#include <fstream>
#include <algorithm>
bool automatic;
unsigned injections=0,fastChanges=0;
bool xbFlag(const char* name){return automatic && (std::string(name)=="fast-boot" || std::string(name)=="skip-intro-movie");}
void reoRetailMark(const char* s){
    if(strstr(s,"MOVIE opening Start consumed"))++injections;
    if(strstr(s,"FAST boot stage"))++fastChanges;
}
namespace reo_parent_natural{
std::atomic<std::size_t> actualOwnerBindingCount{};
[[noreturn]] void refuseUnguardedSource(std::uint32_t){abort();}
}
constexpr unsigned boot=0x700000, front=0x710000, owner=0x720000, vt=0x730000;
std::vector<unsigned> releases,visual;
unsigned opened=0,titles=0;
void service(uint8_t* rdram,R5900Context* ctx,PS2Runtime*){
    auto pc=ctx->pc,arg=GPR_U32(ctx,4);
    ctx->r[2]=0;
    switch(pc){
    case 0x14f100:ctx->r[2]=1;break; // active card UI
    case 0x59aef0:case 0x5996c0:break; // title drawing
    case 0x1482c0:break; // per-tick logo display
    case 0x147ad0: visual.push_back(arg);break;
    case 0x143a80:assert(arg==14);break; // movie-enabled retail mode
    case 0x396770: WRITE32(0x3036a0,owner);WRITE32(owner,vt);
        WRITE32(vt+0x1c,0x741000);WRITE32(vt+0x14,0x741004);++opened;break;
    case 0x136a80:assert(std::string((char*)rdram+arg)=="PS2opening.sfd");ctx->r[2]=11;break;
    case 0x1b6478:case 0x1b62d0:case 0x1b6240:assert(arg==owner);break;
    case 0x139f60:if(std::string((char*)rdram+GPR_U32(ctx,6))=="demo/file2_010.adx")++titles;
        else assert(std::string((char*)rdram+GPR_U32(ctx,6))=="demo/opening.adx");break;
    case 0x13a130:case 0x139b80:case 0x599ec0:case 0x15cd70:break;
    case 0x139990:case 0x395c50:case 0x147bb0: releases.push_back(pc);break;
    case 0x741000:case 0x741004:assert(arg==owner);releases.push_back(pc);break;
    default:fprintf(stderr,"unexpected external call %08x\n",pc);abort();
    }
    ctx->pc=GPR_U32(ctx,31);
}
void setup(PS2Runtime&);
int main(int argc,char** argv){
    automatic=argc==3;
    PS2Runtime rt;setup(rt);xbInstallCardBoot(rt);
    std::vector<uint8_t> mem(32<<20);auto* rdram=mem.data();
    std::ifstream image(argv[1],std::ios::binary);
    assert(image.read((char*)rdram,mem.size()));
    R5900Context c{};c.r[29]=0x780000;
    auto call=[&](unsigned pc,unsigned a0,unsigned ra=0x100001){
        c.pc=pc;c.r[4]=a0;c.r[31]=ra;rt.lookupFunction(pc)(rdram,&c,&rt);assert(c.pc==ra);
    };
    for(unsigned s=0;s<=13;++s)for(unsigned v=0;v<256;++v)for(unsigned p=0;p<=13;++p)
        assert(xbShortenSplash(p,s,v)==(s>=7 && s<=11 && p+1==s && v==128));
    WRITE8(boot+9,3); WRITE8(boot+10,128);call(0x1483c0,boot);
    assert(READ8(boot+9)==3 && READ8(boot+10)==128);
    WRITE8(boot+9,4); call(0x1483c0,boot);assert(READ8(boot+10)==127);
    WRITE8(boot+9,12);WRITE32(0x300a68,0);call(0x1483c0,boot);assert(READ8(boot+9)==12);
    WRITE8(boot+9,6);call(0x1483c0,boot);assert(READ8(boot+9)==7 && READ8(boot+10)==128);
    unsigned ticks=0;
    while(READ8(boot+9)!=12 && ticks<641){call(0x1483c0,boot);++ticks;}
    assert(READ8(boot+9)==12 && ticks==(automatic?105:640) && fastChanges==(automatic?5:0));
    assert(std::count(visual.begin(),visual.end(),7u)==5 && std::count(visual.begin(),visual.end(),8u)==5);
    WRITE32(0x5b7d00,front);
    // Logically distinct resources for the player and its opening audio.
    call(0x58d260,0);assert(READ8(front+2)==1 && opened==1 && READ32(0x3036a0)==owner);
    WRITE8(0x3036a0+0x80,2);
    call(0x58d260,0);assert(READ8(front+2)==2);
    call(0x599670,front,0x599d34);assert(!READ32(front+0x5c)); // title caller
    if(!automatic){
        call(0x58d260,0);assert(!READ32(front+0x5c));
        WRITE32(0x300880,0x8000); // manual Start
    }
    call(0x58d260,0);assert(READ32(front+0x5c)==1);
    assert(READ16(front+0x52)==(automatic?0:0x8000) && injections==unsigned(automatic));
    WRITE32(0x300880,0);
    unsigned cleanupTicks=0;
    while(READ8(front+1)==0 && cleanupTicks<40){call(0x58d260,0);++cleanupTicks;}
    assert(READ8(front+1)==1 && READ8(front+2)==0 && READ32(front+0x5c)==0 && READ32(0x3036a0)==0);
    assert((releases==std::vector<unsigned>{0x139990,0x741000,0x741004,0x395c50,0x147bb0}));
    call(0x58d260,0);assert(titles==1 && READ8(front+2)==1);
    while(READ8(front+2)!=3){assert(READ8(front+2)==1 || READ8(front+2)==2);call(0x58d260,0);}
    call(0x58d260,0);
    assert((READ32(front)&0xffffff)==0x030100 && READ32(front+0x5c)==0);
    WRITE32(0x300880,0x8000);call(0x58d260,0);
    assert(READ32(front+0x5c)==1 && injections==unsigned(automatic));
    printf("PASS %s Start / %u splash ticks; original opening acquisition, latch, fade, ordered teardown, owner clear and title state 030100, separate manual title Start accepted; media and input modeled.\n",automatic?"injected":"physical-model",ticks);
}
