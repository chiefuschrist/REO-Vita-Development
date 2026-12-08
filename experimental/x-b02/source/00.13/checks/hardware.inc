#include "../src/hw_vram.h"

// The serial retail runtime rasterizer stands in for GXM fragment generation.
// The packet, texture decode, state snapshots, dirty tiles and final resolver
// are the production implementation. Device precision and edge rules are unmodeled.
unsigned wideCalls=0;
bool failWide=false;
XbGpuResult modelWideDraw(const XbHwDraw& d){
    ++wideCalls;
    assert(d.states && d.count==4 && d.texture && d.texture->width==8);
    assert(d.states[0].abe!=d.states[1].abe);
    std::vector<uint8_t> oracle(d.ram,d.ram+d.size);
    GS sw{};sw.m_vram=oracle.data();sw.m_vramSize=d.size;
    sw.m_ctx[0]=d.ctx;sw.m_prim=d.prim;sw.m_pabe=d.pabe;
    for(unsigned i=0;i<d.count;++i){
        d.states[i].apply(sw.m_ctx[0],sw.m_prim);
        std::copy_n(d.triangles[i].data(),3,sw.m_vtxQueue);
        sw.m_rasterizer.drawPrimitive(&sw);
    }
    const unsigned pitch=(d.w+7)&~7;
    std::vector<uint32_t> pix(pitch*d.h);
    std::vector<float> z(pitch*d.h);
    std::vector<uint8_t> tag(pitch*d.h);
    unsigned changed=0,last=0;
    for(int y=0;y<d.h;++y)for(int x=0;x<d.w;++x){
        unsigned i=y*pitch+x;
        unsigned co=hwColorOffset(d,x+d.x,y+d.y);
        unsigned zo=hwZOffset(d,x+d.x,y+d.y);
        unsigned zMask=hwZMask((d.ctx.zbuf>>24)&15),zb=zMask==0xffff?2:4;
        unsigned cb=xbIs16(d.ctx.frame.psm)?2:4;
        uint32_t value=0;memcpy(&value,oracle.data()+zo,zb);
        z[i]=float(value&zMask)*0x1p-32f;memcpy(&pix[i],oracle.data()+co,cb);
        if(cb==2)pix[i]=xbExpand16(pix[i]);
        if(memcmp(oracle.data()+zo,d.ram+zo,zb)||memcmp(oracle.data()+co,d.ram+co,cb)){
            tag[i]=1;last=i;++changed;
        }
    }
    assert(changed>25);
    XbDirtyTiles tiles(d);
    unsigned n=0;
    if(failWide){
        std::vector<uint8_t> original(d.ram,d.ram+d.size);
        tag[last]=2;
        assert(!hwResolve(d,tiles,pix.data(),z.data(),tag.data(),pitch,n));
        tag[last]=1;z[last]=NAN;
        assert(!hwResolve(d,tiles,pix.data(),z.data(),tag.data(),pitch,n));
        assert(n==0 && memcmp(original.data(),d.ram,d.size)==0);
        return XbGpuResult::Failed;
    }
    assert(hwResolve(d,tiles,pix.data(),z.data(),tag.data(),pitch,n) && n==changed);
    assert(memcmp(oracle.data(),d.ram,d.size)==0);
    return XbGpuResult::Committed;
}
void hardwareTests(){
    auto seed=memory();GS gs{};gs.m_vramSize=seed.size();GSContext c{};
    c.frame={0,3,GS_PSM_CT32,0x04020308};c.scissor={0,180,0,100};
    c.zbuf=uint64_t(1)<<24|100;c.test=(1<<16)|(2<<17)|1|(5<<1)|(15<<4);
    c.tex0.tbp0=32*80;c.tex0.tbw=1;c.tex0.tw=c.tex0.th=3;
    c.tex0.psm=GS_PSM_CT32;c.tex0.tcc=1;c.tex0.tfx=1;
    for(unsigned p=0;p<6*8192;p+=4){
        const uint32_t clear=0xb6000000;
        memcpy(seed.data()+100*8192+p,&clear,4);
    }
    for(unsigned y=0;y<8;++y)for(unsigned x=0;x<8;++x){
        uint32_t texel=0x00ce02f7|((x%3?128u:7u)<<24);
        memcpy(seed.data()+GSPSMCT32::addrPSMCT32(c.tex0.tbp0,1,x,y),&texel,4);
    }
    auto draw=[&](std::vector<uint8_t>& mem,bool capture,unsigned kind){
        gs.m_vram=mem.data();gs.m_ctx[0]=c;gs.m_prim={};gs.m_prim.type=static_cast<decltype(gs.m_prim.type)>(kind);
        gs.m_prim.tme=gs.m_prim.fst=1;hardwareMode=capture;
        if(capture)ps2GsTriangleBatchBegin(&gs);
        for(unsigned i=0;i<4;++i){
            auto& state=gs.activeContext();state.alpha=i&1?0x44:0x64;state.fba=i&1;gs.m_prim.iip=i&1;gs.m_prim.abe=i&1;
            for(int k=0;k<3;++k){
                auto& v=gs.m_vtxQueue[k];v={};v.q=1;v.r=123;v.g=73;v.b=255;v.a=128;
                v.x=8+10*i+(k==1?74:0);v.y=4+8*i+(k==2?62:0);
                v.z=4096+(i==2?0:i*256)+k*256;v.u=k==1?7*16:0;v.v=k==2?7*16:0;
            }
            gs.m_rasterizer.drawPrimitive(&gs);
        }
        gs.activeContext().alpha=0x123456;gs.activeContext().fba=0;gs.m_prim.iip=1;gs.m_prim.abe=0;
        if(capture)ps2GsTriangleBatchEnd(&gs);
        assert(gs.activeContext().alpha==0x123456 && gs.activeContext().fba==0 && gs.m_prim.iip && !gs.m_prim.abe);
    };
    modelHardware=true;fastMode=false;enabled=false;accel=false;
    for(unsigned kind:{GS_PRIM_TRIANGLE,GS_PRIM_TRISTRIP,GS_PRIM_TRIFAN}){
        for(unsigned fmt:{0u,2u,10u})for(bool fail:{false,true}){
            c.frame.psm=fmt;
            c.zbuf=100|(uint64_t(fmt?fmt:1)<<24);
            auto original=seed,result=seed;gpuFailure=0;failWide=fail;
            auto calls=wideCalls;auto accepted=gpuTriangles.load();
            draw(original,false,kind);draw(result,true,kind);
            assert(calls+1==wideCalls && original==result);
            assert(gpuFailure.load()==unsigned(fail) && gpuTriangles.load()-accepted==(fail?0:4));
        }
    }
    failWide=modelHardware=hardwareMode=false;gpuFailure=0;
    puts("PASS modeled TFX list/strip/fan transport, mixed blend state, textured alpha, CT32/16/16S and varying Z24/16/16S, masked swizzled resolve, late invalid tags/NaN and ordered CPU replay");
}
