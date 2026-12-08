// Both routes start with the same randomized words and GS state. Compare all
// 4 MiB, including padding, texture pages and bytes outside the draw rectangle.
void configure(GS& gs,unsigned id){
    uint32_t rng=id+0x82adb;
    auto next=[&](){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return rng;};
    auto& c=gs.m_ctx[0];c={};gs.m_prim={};gs.m_prim.type=GS_PRIM_SPRITE;
    unsigned formats[]={0,1,2,10};c.frame={uint32_t(id%7==0?509:1),2,static_cast<uint8_t>(formats[next()%4]),0};
    unsigned masks[]={0,0,~0u,0x00ffffff,0x8903104f,0x8000};c.frame.fbmsk=masks[next()%6];
    c.zbuf=(id%5==0?c.frame.fbp:id%9==0?510:40)|(uint64_t(formats[next()%4])<<24)|(uint64_t(next()%3==1)<<32);
    auto date=next()%3==1,zte=next()%5!=0;
    c.test=(uint64_t(zte)<<16)|(uint64_t(next()%4)<<17)|(uint64_t(date)<<14)|(uint64_t(next()%2)<<15);
    if(next()%2)c.test|=1|(next()%8<<1)|(next()%256<<4)|(next()%4<<12);
    gs.m_prim.abe=next()%2;c.fba=next()%2;gs.m_pabe=next()%2;
    uint8_t equations[]={0x64,0x44,0x48,0x00,0x24,0x39,0xb};
    c.alpha=equations[next()%7]|(uint64_t(id%3==0?128:next()%256)<<32);
    auto& a=gs.m_vtxQueue[0];auto& b=gs.m_vtxQueue[1];a={};b={};
    a.x=0;a.y=0;b.x=96;b.y=64;
    c.scissor={uint16_t(next()%6),uint16_t(87+next()%9),uint16_t(next()%5),uint16_t(58+next()%6)};
    if(id%17==0){c.scissor={0,19,0,7};}
    b.r=next();b.g=next();b.b=next();b.a=id%4==0?128:next();
    const uint32_t depths[]={0,1,0xabab,0xffff,0x01000000,0x80808080,~0u};b.z=depths[next()%7];
    gs.m_prim.tme=id%2;
    if(gs.m_prim.tme){
        gs.m_prim.fst=id%4!=1;c.tex0.psm=id%6==1?GS_PSM_T8:GS_PSM_CT32;
        c.tex0.tbw=2;c.tex0.tw=7;c.tex0.th=6;c.tex0.cbp=180*32;c.tex0.cpsm=0;
        c.tex0.tbp0=(id%13==0?c.zbuf&511:id%11==0?c.frame.fbp:100)*32;
        c.tex0.tfx=next()%4;c.tex0.tcc=next()%2;c.clamp=id%3==1?5:0;c.tex1=id%3==2?32:0;
        a.u=0;a.v=0;b.u=id%3==0?96*16:69*16;b.v=64*16;
        a.q=b.q=1;b.s=.81f;b.t=.7f;
        if(id%5==1)std::swap(a.u,b.u);
    }
}
void runLargeChecks(){
    auto seed=memory();unsigned samples=768;
    unsigned long long prev[RouteCount];for(int i=0;i<RouteCount;++i)prev[i]=paths[i].calls.load();
    for(unsigned id=0;id<samples;++id){
        GS ref{},candidate{};configure(ref,id);configure(candidate,id);
        auto a=seed,b=seed;ref.m_vram=a.data();candidate.m_vram=b.data();
        ref.m_vramSize=candidate.m_vramSize=a.size();
        accel=enabled=false;ref.m_rasterizer.drawPrimitive(&ref);
        accel=true;enabled=id%8>=3;candidate.m_rasterizer.drawPrimitive(&candidate);
        if(stopped||a!=b){
            auto it=std::mismatch(a.begin(),a.end(),b.begin());
            auto& c=ref.m_ctx[0];std::fprintf(stderr,"case=%u mismatch=%zu test=%llx zbuf=%llx srcZ=%x frame=%u mask=%x tme=%u abe=%u alpha=%llx\n",id,size_t(it.first-a.begin()),(unsigned long long)c.test,(unsigned long long)c.zbuf,ref.m_vtxQueue[1].z,c.frame.psm,c.frame.fbmsk,ref.m_prim.tme,ref.m_prim.abe,(unsigned long long)c.alpha);
            std::abort();
        }
    }
    printf("PASS %u randomized full-VRAM comparisons. Completed routes:",samples);
    for(unsigned i=0;i<RouteCount;++i)printf(" %s=%llu",routeNames[i],paths[i].calls.load()-prev[i]);
    puts("");
}
void benchmarkSprites(){
    using Clock=std::chrono::steady_clock;
    const char* labels[]={"dualClear","maskedZ24","conditionalDATE","blendGEQUAL","smallSolid","texturedSTQ","gpuDepth","gpuDATE"};
    auto seed=memory();
    for(unsigned test=0;test<8;++test){
        auto ref=seed,candidate=seed;
        unsigned repeat=test==4?512:3;
        double elapsed[2]{};unsigned before=sceneCount;
        for(unsigned route=0;route<2;++route){
            GS gs{};auto& bytes=route?candidate:ref;
            gs.m_vram=bytes.data();gs.m_vramSize=bytes.size();
            auto& c=gs.m_ctx[0];c={};
            c.frame={0,10,GS_PSM_CT32,test==1?0xff030004u:0u};
            c.zbuf=180|(uint64_t(test==1?1:0)<<24);
            c.test=(1<<16)|((test>=2?2:1)<<17);
            if(test==2||test==7)c.test|=1<<14;
            if(test==4)c.test=0;
            if(test==3){gs.m_prim.abe=1;c.alpha=0x6000000064ull;}
            gs.m_prim.type=GS_PRIM_SPRITE;
            c.scissor={0,639,0,447};int w=test==4?20:640,h=test==4?8:448;
            auto& a=gs.m_vtxQueue[0];auto& b=gs.m_vtxQueue[1];
            a={};b={};b.x=w;b.y=h;b.z=0x829de000;
            b.r=193;b.g=100;b.b=75;b.a=137;
            if(test>=5){
                gs.m_prim.tme=1;gs.m_prim.fst=test!=5;c.tex0.psm=GS_PSM_CT32;
                c.tex0.tw=10;c.tex0.th=9;c.tex0.tbw=16;c.tex0.tbp0=330*32;
                // GPU proof uses the complete declared input domain, even outside active UV.
                c.tex0.tw=9;c.tex0.th=9;c.tex0.tbw=8;
                c.tex0.tfx=1;c.tex0.tcc=1;
                a.q=b.q=1;b.s=0.84f;b.t=0.65f;
                b.u=320*16;b.v=224*16;
                c.tex1=test==5?32:0;
            }
            enabled=route&&test>=6;accel=route;
            auto begin=Clock::now();
            for(unsigned j=0;j<repeat;++j)gs.m_rasterizer.drawPrimitive(&gs);
            elapsed[route]=std::chrono::duration<double,std::milli>(Clock::now()-begin).count();
        }
        assert(!stopped&&ref==candidate);
        if(test>=6)assert(sceneCount==before+repeat);
        printf("host %s %dx%d draws=%u reference_ms=%.3f candidate_ms=%.3f%s\n",labels[test],test==4?20:640,test==4?8:448,
          repeat,elapsed[0],elapsed[1],test>=6?" (modeled GPU transport)":"");
    }
}
void blendAndSampleChecks(){
    auto seed=memory();
    for(unsigned eq=0;eq<256;++eq){
        auto ref=seed,b=seed;
        for(unsigned pass=0;pass<2;++pass){
            GS gs{};gs.m_vram=(pass?b:ref).data();gs.m_vramSize=b.size();
            auto& c=gs.m_ctx[0];c={};c.frame={1,2,GS_PSM_CT32,0x08020001};c.scissor={1,76,2,42};
            c.test=(1<<16)|(2<<17)|((eq&1)<<14);c.fba=(eq>>1)&1;
            c.zbuf=16|(uint64_t(eq&1)<<24);
            c.alpha=eq|(uint64_t((23+eq)%256)<<32);
            gs.m_prim={};gs.m_prim.type=GS_PRIM_SPRITE;gs.m_prim.abe=1;
            gs.m_vtxQueue[0]={};auto& v=gs.m_vtxQueue[1];v={};v.x=80;v.y=48;
            v.r=21;v.g=203;v.b=189;v.a=eq;v.z=eq&1?0x008020aa:0x71335577;
            enabled=false;accel=pass;gs.m_rasterizer.drawPrimitive(&gs);
        }
        assert(ref==b);
    }
    for(unsigned k=0;k<512;++k){
        uint32_t p[4];memcpy(p,seed.data()+16*k,sizeof p);
        for(int x=0;x<16;++x)for(int y=0;y<16;++y){
            auto actual=spriteBilerp(p[0],p[1],p[2],p[3],float(x)/16,float(y)/16,true);
            uint32_t expected=0;
            for(int i=0;i<32;i+=8)expected|=uint32_t(lerpChannel(p[0]>>i,p[1]>>i,p[2]>>i,p[3]>>i,float(x)/16,float(y)/16))<<i;
            assert(actual==expected);
        }
    }
    puts("PASS 256 blend-selector full-VRAM comparisons and 131072 FST bilinear samples");
}
