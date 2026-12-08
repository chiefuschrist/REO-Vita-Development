#include "Common.h"
#include "movie_boot.h"
#include "card_boot.h"
#include <fstream>
#include <algorithm>
#include "record_model.h"
#include "runtime/memory_card/card_rpc.h"
bool automatic,autoTitle;
unsigned menuTicks{},physicalTitles{},autoTitles{};
unsigned injections=0,fastChanges=0;
bool xbFlag(const char* name){if(std::string(name)=="auto-title-start")return autoTitle;
    if(std::string(name)=="no-save-boot")return automatic;
    return automatic && (std::string(name)=="fast-boot" || std::string(name)=="skip-intro-movie");}
void reoRetailMark(const char* s){
    if(strstr(s,"MOVIE opening Start consumed"))++injections;
    if(strstr(s,"PAD title accepted source=guest"))++physicalTitles;
    if(strstr(s,"PAD title accepted source=auto-title"))++autoTitles;
    if(strstr(s,"MOVIE enter pc=0058d470"))++menuTicks;
    if(strstr(s,"FAST boot stage"))++fastChanges;
}
namespace reo_parent_natural{
std::atomic<std::size_t> actualOwnerBindingCount{};
[[noreturn]] void refuseUnguardedSource(std::uint32_t){abort();}
}
constexpr unsigned boot=0x700000, front=0x710000, owner=0x720000, vt=0x730000;
std::vector<unsigned> releases,visual;
unsigned opened=0,titles=0,scenarioInit=0;
void service(uint8_t* rdram,R5900Context* ctx,PS2Runtime*){
    auto pc=ctx->pc,arg=GPR_U32(ctx,4);
    ctx->r[2]=0;
    switch(pc){
    case 0x619120:++scenarioInit;break; // external scenario resources
    case 0x13b0f0:case 0x146340:case 0x15a370:case 0x15a270:case 0x13b040:case 0x13b9c0:case 0x1438b0:break;
    case 0x146240:case 0x1e7e40:case 0x1e8230:case 0x1e8380:case 0x1dabb0:case 0x1e0f00:break; // axis math, rumble/timing helpers
    case 0x114f18: break; // EE cache maintenance
    case 0x107ab0:memcpy(rdram+arg,rdram+GPR_U32(ctx,5),GPR_U32(ctx,6));ctx->r[2]=arg;break;
    case 0x134518:{unsigned req=0x755000;assert(GPR_U32(ctx,5)==0x0101800c);
        WRITE32(req,arg);WRITE32(req+4,GPR_U32(ctx,5));dbc(rdram,req,req,0x8000131a);
        assert(READ32(req+8)==1 && READ32(req+0x20c)==0);WRITE8(GPR_U32(ctx,7),READ8(req+12));break;}
    case 0x134630:break;
    case 0x599ef0:case 0x144050:case 0x58d990:case 0x59a5a0:break;
    case 0x59a720: WRITE8(front+2,4); break; // movie-backed menu backdrop completion
    case 0x107c68:memset(rdram+arg,GPR_U32(ctx,5),GPR_U32(ctx,6));break;
    case 0x13b080:break;
    case 0x14f100:ctx->r[2]=1;break; // active card UI
    case 0x59aef0:case 0x5996c0:break; // title drawing
    case 0x1482c0:break; // per-tick logo display
    case 0x147ad0: visual.push_back(arg);break;
    case 0x143a80:assert(arg==14 || arg==0x52);break; // movie-enabled retail mode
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
    automatic=argc>=3; autoTitle=argc>=4;bool injectTitle=argc==4;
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

    assert((READ32(front)&0xffffff)==0x030100 && !READ32(front+0x5c));
    reo::Input in;in.init();physical(0);in.update();
    constexpr unsigned buf=0x752000,slot=0x271d40;
    WRITE32(slot,1);WRITE32(slot+4,1);WRITE32(slot+16,buf);
    WRITE8(0x33d050,1); WRITE8(0x33d056,0);
    WRITE32(0x33c5f8,0x758000);WRITE8(0x300778,1);
    unsigned seq=0;
    auto publish=[&]{
        in.update(); unsigned rec=buf+(seq%2)*128;
        makeRecord(rdram,rdram+rec,in.get_pad(0));
        WRITE32(rec+124,++seq);
        assert(READ8(rec+2)==18 && READ32(rec+46)==0x3fffffff);
    };
    auto consume=[&]{
        publish();
        call(0x1e10f0,0);call(0x13c2c0,0);
        assert(READ8(0x33d050)==(seq==1?2:1));
    };
    consume();consume(); // profile setup, then first ordinary report
    assert(READ8(0x33d057)==2 && READ8(0x33d071)==0x73);
    call(0x13cb90,0);assert(c.r[2]==1);
    call(0x12b280,0);assert(c.r[2]==1); // same sequence -> real command/reply path
    // Queue an entire tap between game polls, including when duplicated history is returned.
    if(!injectTitle){
        physical(SCE_CTRL_START);physical(0);publish();publish();
        assert(in.get_pad(0).buttons==0xfff7);
        consume();assert(READ32(0x300880)==0x8000 && READ32(0x300888)==0x8000);
    } else {consume();assert(!READ32(0x300880));}
    call(0x58d260,0);
    assert(READ32(front+0x5c)==1 && READ16(front+0x52)==(injectTitle?0:0x8000));
    assert(autoTitles==unsigned(injectTitle) && physicalTitles==unsigned(!injectTitle));
    consume();assert(in.get_pad(0).buttons==0xffff && READ32(0x300880)==0 && READ32(0x300884)==(injectTitle?0:0x8000));
    for(unsigned i=0;i<60 && READ8(front)==0;++i)call(0x58d260,0);
    assert(READ8(front)==1 && READ32(front+0x5c)==0);
    for(unsigned i=0;i<100 && READ8(front+1)!=5;++i)call(0x58d260,0);
    assert(menuTicks && (READ16(front)==0x0501));
    physical(SCE_CTRL_CROSS);consume();assert(READ32(0x300880)==0x10);call(0x58d260,0);
    assert(READ8(front)==2 && READ32(front+0x64)==0);
    physical(0);consume();call(0x58d260,0);
    static const std::pair<unsigned,unsigned> buttons[]={{SCE_CTRL_SELECT,1},{SCE_CTRL_UP,0x10},{SCE_CTRL_DOWN,0x40},
        {SCE_CTRL_LEFT,0x80},{SCE_CTRL_RIGHT,0x20},{SCE_CTRL_LTRIGGER,0x400},{SCE_CTRL_RTRIGGER,0x800},
        {SCE_CTRL_TRIANGLE,0x1000},{SCE_CTRL_CIRCLE,0x2000},{SCE_CTRL_CROSS,0x4000},{SCE_CTRL_SQUARE,0x8000}};
    for(auto [raw,ps2]:buttons){
        physical(raw,37,218,55,245);consume();assert(in.get_pad(0).buttons==uint16_t(~ps2));
        assert(READ16(0x33d022)==uint16_t((ps2>>8)|(ps2<<8)));
        assert(READ8(0x33d024)==55 && READ8(0x33d025)==245 && READ8(0x33d026)==37 && READ8(0x33d027)==218);
        consume();assert(in.get_pad(0).buttons==uint16_t(~ps2) && READ32(0x300880)==0);
        physical(0);consume();assert(in.get_pad(0).buttons==0xffff);
    }
    physical(SCE_CTRL_START|SCE_CTRL_CROSS);physical(0);physical(SCE_CTRL_START);physical(0);
    for(auto expected:{0xbff7,0xffff,0xfff7,0xffff}){consume();assert(in.get_pad(0).buttons==expected);}
    physical(SCE_CTRL_CROSS);publish();sampleResult=-1;publish();assert(in.get_pad(0).buttons==0xffff);
    sampleResult=1;physical(0);consume();
    // A second, separately seeded checkpoint exercises the selection-complete handoff.
    // The frontend's selection owner and the completed choices are fixture inputs.
    call(0x59d050,front);assert(READ32(front+0x70)==1);
    call(0x58db60,front);
    unsigned task=0x2f4e90+4*32;
    assert(READ16(task)==4 && READ32(task+4)==0x6190c0);
    call(READ32(task+4),task);assert(READ8(task+8)==1 && scenarioInit==1);
    assert(injections==unsigned(automatic));
    printf("PASS opening=%s title=%s actual title latch, release, main menu 0501, Cross to Single Play. Actual libpad2 latest record/read, stable RPC, DS2 mode, all twelve buttons, axes, held/release and queued taps. Retail digital translation, held/edge globals and title/menu dispatch executed. Separate seeded selection-complete fixture installed and invoked 6190c0. Media, analog math, scenario resources, sceCtrl device and scheduling modeled.\n",automatic?"auto":"manual",injectTitle?"auto":"guest");
}
