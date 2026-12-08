// A deterministic host transport. Coverage on real GXM uses hardware edge
// rules. Register/VRAM routing, decode, batch decisions and commit are real.
bool fastMode=false,hardwareMode=false,broken=false;
bool coarseMode=false;
bool xbCoarseTexture(){return coarseMode;}
bool xbFastGeometry(){return fastMode;}
bool xbGpuGeometry(){return hardwareMode;}
void xbGeometryKick(){}
bool modelHardware=false;
XbGpuResult modelWideDraw(const XbHwDraw&);
unsigned spriteJobs=0;
bool exerciseResidentSprites=false;
XbGpuResult xbHwDraw(const XbHwDraw& d){
    if(routeToResident)return resident_model::offerResident(d)?XbGpuResult::Committed:XbGpuResult::Declined;
    if(exerciseResidentSprites && d.prim.type==GS_PRIM_SPRITE){
        assert(d.count==2 && d.replay && d.owner && d.states);
        const auto& a=d.triangles[0];const auto& b=d.triangles[1];
        assert(a[0].x==a[2].x && a[0].y==a[1].y && b[2].x==a[1].x && b[2].y==a[2].y);
        for(auto& tri:{a,b})for(auto& v:tri){assert(v.a==b[2].a && v.z==b[2].z);}
        ++spriteJobs;d.replay(d);return XbGpuResult::Committed;
    }
    return modelHardware?modelWideDraw(d):XbGpuResult::Declined;
}
const uint32_t* xbTriangleScene(const XbTriangleVertex* v,unsigned n,int w,int h,const XbTextureView* tex){
    if(broken)return nullptr;
    static uint32_t result[xbWidth*xbHeight];
    for(int y=0;y<h;++y)std::fill_n(result+y*xbWidth,w,0);
    for(unsigned i=0;i<3*n;i+=3){
        const auto a=v[i],b=v[i+1],c=v[i+2];
        float area=(b.y-c.y)*(a.x-c.x)+(c.x-b.x)*(a.y-c.y);
        if(fabs(area)<.001f)continue;
        for(int y=0;y<h;++y)for(int x=0;x<w;++x){
            float u=((b.y-c.y)*(x+.5f-c.x)+(c.x-b.x)*(y+.5f-c.y))/area;
            float t=((c.y-a.y)*(x+.5f-c.x)+(a.x-c.x)*(y+.5f-c.y))/area;
            if(std::min({u,t,1-u-t})<-.0001f)continue;
            result[y*xbWidth+x]=tex?(tex->pixels[0]|0xff000000u):c.rgb;
        }
    }
    return result;
}
void geometryTests(){
    auto seed=memory();GS gs{};gs.m_vramSize=seed.size();
    accel=true;enabled=false;stopped=false;
    auto config=[&](unsigned id){
        gs.m_prim={};gs.m_prim.type=GS_PRIM_TRISTRIP;
        auto& c=gs.m_ctx[0];c={};c.frame={0,2,GS_PSM_CT32,0};
        c.scissor={0,95,0,63};c.zbuf=100;
        auto& q=gs.m_vtxQueue;
        for(int i=0;i<3;++i){q[i]={};q[i].r=50;q[i].g=75;q[i].b=190;q[i].a=128;q[i].q=1;q[i].z=0xabcdef;}
        q[0].x=5;q[0].y=2;q[1].x=77;q[1].y=16;q[2].x=10;q[2].y=57;
        if(id<96){
            c.frame.psm=std::array<unsigned,4>{0,1,2,10}[id%4];
            c.frame.fbmsk=id%3?0:0xff030004;
            c.test=(1u<<16)|((id%4)<<17)|((id%7==3)<<14);
            if(id%5==1)c.test|=1|(2<<1)|(142<<4)|((id%4)<<12);
            c.zbuf|=uint64_t(std::array<unsigned,4>{0,1,2,10}[(id/4)%4])<<24;
            if(id%2)c.zbuf|=1ull<<32;
            gs.m_prim.abe=id%3!=0;c.alpha=0x6000000064ull;c.fba=id%2;
            gs.m_prim.iip=id%3==2;
            q[0].z+=17;q[1].r+=41;
        }
    };
    for(unsigned id=0;id<96;++id){
        config(id);auto a=seed,b=seed;
        fastMode=false;gs.m_vram=a.data();gs.m_rasterizer.drawPrimitive(&gs);
        fastMode=true;gs.m_vram=b.data();gs.m_rasterizer.drawPrimitive(&gs);
        if(a!=b){fprintf(stderr,"triangle CPU full-VRAM mismatch case %u\n",id);abort();}
    }
    // Exercise the actual batcher, including its register barrier, constant Z,
    // DATE, masks, strict Z overlapping triangles and data/CLUT invalidation.
    for(unsigned id=0;id<10;++id){
        config(100);auto a=seed,b=seed;auto& c=gs.m_ctx[0];
        if(id<5){c.test=(1<<16)|((id%3+1)<<17);c.frame.fbmsk=id%2?0xff00:0;c.zbuf|=1ull<<24;}
        if(id==3)c.test|=(1<<14)|(1<<15);
        bool textured=id>=5;
        if(textured){
            gs.m_prim.tme=1;gs.m_prim.fst=1;c.tex0.psm=id<8?0:GS_PSM_T8;c.tex0.tw=c.tex0.th=3;
            c.tex0.tbw=2;c.tex0.tbp0=32*80;c.tex0.cbp=32*100;c.tex0.tfx=1;
        }
        auto path=[&](std::vector<uint8_t>& mem,bool hw){
            hardwareMode=hw;fastMode=false;gs.m_vram=mem.data();
            if(textured){ // One color at all sampled UV, index zero in palette.
                memset(gs.m_vram+c.tex0.tbp0*256,0,8192);
                uint32_t color=0xff123456+id;
                unsigned base=c.tex0.psm==0?c.tex0.tbp0:c.tex0.cbp;
                memcpy(gs.m_vram+base*256,&color,4);
            }
            ps2GsTriangleBatchBegin(&gs);
            for(int i=0;i<4;++i){
                gs.m_vtxQueue[2].r=30+i;gs.m_rasterizer.drawPrimitive(&gs);
            }
            ps2GsTriangleBatchBarrier(&gs);
            ps2GsTriangleBatchEnd(&gs);
        };
        path(a,false);auto before=gpuTriangles.load();path(b,true);
        if(a!=b || gpuTriangles.load()!=before+4){fprintf(stderr,"triangle batch case %u accepted=%llu\n",id,(unsigned long long)(gpuTriangles.load()-before));abort();}
    }
    assert(texMiss>=4);
    // Reuse one decoded texture, modify an index byte, then modify the palette.
    {
        hardwareMode=true;config(100);auto mem=seed;gs.m_vram=mem.data();
        gs.m_prim.tme=true;gs.m_prim.fst=true;auto& c=gs.m_ctx[0];
        c.tex0.psm=GS_PSM_T8;c.tex0.tw=c.tex0.th=3;c.tex0.tbw=2;
        c.tex0.tbp0=32*80;c.tex0.cbp=32*100;c.tex0.tfx=1;
        auto run=[&](){ps2GsTriangleBatchBegin(&gs);for(int i=0;i<4;++i)gs.m_rasterizer.drawPrimitive(&gs);ps2GsTriangleBatchEnd(&gs);};
        run();auto hits=texHits.load();auto misses=texMiss.load();run();assert(texHits.load()>hits);
        mem[80*8192]^=1;run();assert(texMiss.load()==misses+1);
        mem[100*8192]^=1;run();assert(texMiss.load()==misses+2);
        auto accepted=gpuTriangles.load();c.tex0.tbp0=0;run();assert(gpuTriangles.load()==accepted);
    }

    // Uniform CT32 alpha survives TEST and makes the ordinary source-alpha
    // blend equation an exact overwrite. A single changed texel must revoke it.
    {
        config(100);auto a=seed,b=seed;auto& c=gs.m_ctx[0];
        c.tex0.psm=0;c.tex0.tbp0=32*80;c.tex0.tbw=1;c.tex0.tw=c.tex0.th=3;c.tex0.tfx=1;c.tex0.tcc=1;
        c.alpha=0x44;c.test=1|(4<<1)|(128<<4);gs.m_prim.abe=true;gs.m_prim.tme=true;gs.m_prim.fst=true;
        auto run=[&](auto& m,bool gpu){hardwareMode=gpu;gs.m_vram=m.data();ps2GsTriangleBatchBegin(&gs);for(int i=0;i<4;++i)gs.m_rasterizer.drawPrimitive(&gs);ps2GsTriangleBatchEnd(&gs);};
        for(int i=0;i<64;++i){uint32_t p=0x80ac1b92;memcpy(a.data()+80*8192+i*4,&p,4);}
        b=a;auto accepted=gpuTriangles.load();run(a,false);run(b,true);assert(a==b&&gpuTriangles.load()==accepted+4);
        a[80*8192+7]^=0x40;b=a;accepted=gpuTriangles.load();run(a,false);run(b,true);assert(a==b&&gpuTriangles.load()==accepted);
    }
    config(100);auto a=seed,b=seed;
    auto four=[&](auto& m,bool hw){
        gs.m_vram=m.data();hardwareMode=hw;ps2GsTriangleBatchBegin(&gs);
        for(int i=0;i<4;++i)gs.m_rasterizer.drawPrimitive(&gs);
        ps2GsTriangleBatchEnd(&gs);
    };
    four(a,false);broken=true;four(b,true);assert(a==b&&gpuFailure.load()==1);
    broken=hardwareMode=fastMode=accel=false;
    puts("PASS 96 untextured triangle full-VRAM comparisons; ten GPU batch/depth/mask/texture cases, texture/CLUT replacement, and detached failure replay");
}
