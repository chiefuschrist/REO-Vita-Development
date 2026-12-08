// Input and target layout mirror a textured strip with live Z traffic. The
// reference and accelerated renderer must produce the same depth and coverage.
// Nearest filtering and horizontal shade reuse intentionally change RGB.
static void workloadTests(){
    auto seed=memory();GS gs{};gs.m_vramSize=seed.size();gs.m_prim={};
    gs.m_prim.type=GS_PRIM_TRISTRIP;gs.m_prim.tme=true;gs.m_prim.iip=false;
    auto& c=gs.m_ctx[0];c={};c.frame={0,5,GS_PSM_CT32,0};c.scissor={0,319,0,223};
    c.zbuf=80;c.test=(1<<16)|(2<<17);c.tex0.psm=GS_PSM_CT32;c.tex0.tbp0=200*32;
    c.tex0.tw=c.tex0.th=6;c.tex0.tbw=1;c.tex0.tfx=1;c.tex1=1<<5;c.clamp=5;
    auto& v=gs.m_vtxQueue;for(int i=0;i<3;++i){v[i]={};v[i].r=v[i].g=v[i].b=v[i].a=128;v[i].q=1;v[i].z=0xf0000000u+i*791;}
    v[0].x=1;v[0].y=1;v[1].x=315;v[1].y=23;v[2].x=55;v[2].y=221;
    v[1].s=.99;v[2].t=.97;v[1].q=.78;v[2].q=1.25;
    for(int uniform=-1;uniform<2;++uniform){
        coarseMode=uniform>=0;
        if(uniform==1)memset(seed.data()+200*8192,0x60,16384);
        auto ref=seed,fast=seed;
        const auto begin=std::chrono::steady_clock::now();
        fastMode=false;gs.m_vram=ref.data();for(int i=0;i<8;++i)gs.m_rasterizer.drawPrimitive(&gs);
        const auto mid=std::chrono::steady_clock::now();auto before=triangleReuse.load();
        fastMode=true;gs.m_vram=fast.data();for(int i=0;i<8;++i)gs.m_rasterizer.drawPrimitive(&gs);
        const auto end=std::chrono::steady_clock::now();
        assert((triangleReuse.load()>before)==coarseMode);
        assert(std::equal(ref.begin()+80*8192,ref.end(),fast.begin()+80*8192));
        if(uniform!=0)assert(ref==fast);
        printf("PASS synthetic textured geometry uniform=%d same depth; host wall reference/fast %.1f/%.1f ms group hits=%llu\n",uniform,
            std::chrono::duration<double,std::milli>(mid-begin).count(),std::chrono::duration<double,std::milli>(end-mid).count(),
            (unsigned long long)(triangleReuse.load()-before));
    }
    coarseMode=false;
    gs.m_prim.type=GS_PRIM_SPRITE;gs.m_prim.fst=true;gs.m_prim.abe=true;c.alpha=0x6400000064;
    v[0].x=v[0].y=0;v[1].x=320;v[1].y=224;v[1].u=63<<4;v[1].v=63<<4;
    accel=true;enabled=false;
    for(bool alias:{false,true}){
        c.tex0.tbp0=alias?0:200*32;auto a=seed,b=seed;
        auto before=spriteParallel.load();gs.m_vram=a.data();fastMode=false;gs.m_rasterizer.drawPrimitive(&gs);
        gs.m_vram=b.data();fastMode=true;gs.m_rasterizer.drawPrimitive(&gs);
        assert(a==b && (spriteParallel.load()>before)==!alias);
    }
    puts("PASS large live sprites: disjoint row-worker and serial feedback paths matched full VRAM");
    fastMode=true;gs.m_prim.fst=true;c.tex0.cbp=140*32;c.tex0.cpsm=0;c.tex0.csa=1;
    c.tex0.csm=1;c.tex0.tbp0=200*32;c.tex0.tbw=2;c.tex1=0;c.clamp=0;
    gs.m_vram=seed.data();uint32_t word=0xa7000000;
    memcpy(seed.data()+GSPSMCT32::addrPSMCT32(c.tex0.tbp0,2,2,4),&word,4);
    for(unsigned fmt:{GS_PSM_T8H,GS_PSM_T4HL,GS_PSM_T4HH}){
        c.tex0.psm=fmt;unsigned index=fmt==GS_PSM_T8H?0xa7:0x10+(fmt==GS_PSM_T4HL?7:10);
        auto paletteOffset=GSPSMCT32::addrPSMCT32(c.tex0.cbp,1,index&15,index>>4);
        for(uint32_t p:{0x800308a7u,0x90a00317u}){
            memcpy(seed.data()+paletteOffset,&p,4);
            assert(gs.m_rasterizer.sampleTexture(&gs,0,0,1,32,64)==p);
        }
    }
    puts("PASS 8H, 4HL and 4HH swizzled live index and palette updates");
    fastMode=accel=false;
}
