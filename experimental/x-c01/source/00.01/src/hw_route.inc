// The native TFX pass imports authoritative values before hardware testing,
// then resolves only stencil-marked fragments after the packet is complete.
const bool requested=xbGpuGeometry() && xbIsGsWorker() && !gpuFailure.load();
unsigned reject=0; // batch or target extent
const bool bin7=gs->m_prim.tme && gs->m_prim.abe && (context.test&(1<<16)) && !(context.test&(1<<14));
const uint64_t area=geometry && x1>=x0 && y1>=y0?uint64_t(x1-x0+1)*(y1-y0+1):0;
const bool sizeOK=geometry && area && x0>=0 && y0>=0 && x1<int(context.frame.fbw)*64 &&
                  x1-x0+1<=xbWidth && y1-y0+1<=xbHeight;
const bool formatOK=context.frame.psm<=1 || xbIs16(context.frame.psm);
const bool singleOK=count>1 || (bin7 && work>=256);
if(requested){
    if(gs->m_prim.fge){
        unsigned bins[3]{};
        for(unsigned i=0;i<count;++i){
            const auto& t=batch.triangles[i];
            const bool flat=t[0].fog==t[1].fog && t[1].fog==t[2].fog;
            ++bins[flat?(t[0].fog==255?0:1):2];
        }
        for(unsigned i=0;i<3;++i)if(bins[i])fogInputs[i]+=bins[i];
    }
    // Independent counters for each original .13 precondition, in triangles.
    const bool reasons[]={count<2,runs>32,!sizeOK,work<128,area>work*6,!formatOK,gs->m_prim.fge,gs->m_prim.aa1};
    for(unsigned i=0;i<8;++i)if(reasons[i])oldBatchLimits[i]+=count;
}
if(requested && sizeOK && formatOK && (xbGpuFirst() || (singleOK && runs<=64 && work>=32 && area<=work*64))){
    const bool zte=(context.test>>16)&1;
    const unsigned zfmt=(context.zbuf>>24)&15;
    reject=1; // fragment tests or depth
    bool admit=xbSinglePassTest(context)>0;
    if((context.test&(1u<<14)) && context.frame.psm==GS_PSM_CT24)admit=false;
    if(zte && ((zfmt>1 && !xbIs16(zfmt)) || !((context.test>>17)&3)))admit=false;
    const auto& tex=context.tex0;
    if(admit)reject=2; // source format and clamp
    if(gs->m_prim.tme && (tex.tw>9 || tex.th>9 || !tex.tbw || (context.clamp&10) ||
       (tex.psm!=GS_PSM_CT32 && tex.psm!=GS_PSM_CT24 && tex.psm!=GS_PSM_CT16 && tex.psm!=GS_PSM_CT16S &&
        tex.psm!=GS_PSM_T4 && tex.psm!=GS_PSM_T8)))admit=false;
    // A disjoint union proof includes source texels, CLUTs, both attachments
    // and their full PS2 pages. Numeric checks remain per vertex.
    if(admit)reject=3; // page overlap, bounds or coordinates
    if(admit)admit=triangleBatchSafe(context,gs->m_prim,batch.triangles[0].data(),gs->m_texclut,
                                     gs->m_vramSize,x0,y0,x1,y1,true);
    if(admit && gs->m_prim.tme && !gs->m_prim.fst){
        for(unsigned i=0;i<count && admit;++i)for(auto& v:batch.triangles[i])
            if(!std::isfinite(v.s)||!std::isfinite(v.t)||!std::isfinite(v.q)||v.q<=1.e-8f)admit=false;
    }
    XbTextureView texture{};int alpha=-1;
    if(admit)reject=4; // texture cache size or bounds
    if(admit && gs->m_prim.tme)admit=decodeTexture(texture,alpha,true);
    if(admit){
        XbHwDraw draw{gs->m_vram,gs->m_vramSize,context,gs->m_prim,gs->m_pabe!=0,
            batch.triangles.data(),count,x0,y0,x1-x0+1,y1-y0+1,gs->m_prim.tme?&texture:nullptr,batch.states.data()};
        draw.owner=gs;draw.texa=gs->m_texa;draw.clut=gs->m_texclut;
        draw.replay=[](const XbHwDraw& job){
            GS* gs=job.owner;
            const auto savedPrim=gs->m_prim;gs->m_prim=job.prim;
            auto& ctx=gs->activeContext();const auto savedCtx=ctx;
            const auto texa=gs->m_texa;const auto clut=gs->m_texclut;const bool pabe=gs->m_pabe;
            ctx=job.ctx;gs->m_texa=job.texa;gs->m_texclut=job.clut;gs->m_pabe=job.pabe;
            for(unsigned i=0;i<job.count;++i){
                job.states[i].apply(ctx,gs->m_prim);
                const PixelDepthScope depth;
                const BatchTriangleScope scope(job.triangles[i].data(),false,0,0);
                gs->m_rasterizer.drawTriangle(gs);
            }
            ctx=savedCtx;gs->m_prim=savedPrim;gs->m_texa=texa;gs->m_texclut=clut;gs->m_pabe=pabe;
        };
        reject=5; // device calibration or runtime failure
        auto result=xbHwDraw(draw);
        if(result==XbGpuResult::Committed){
            unsigned cache=0,packet=0;
            for(unsigned i=0;i<count;++i){cache+=meshOrigin[i]==2;packet+=meshOrigin[i]==1;}
            xc::cacheQueued+=cache;xc::packetQueued+=packet;
            ++gpuBatches;gpuTriangles+=count;return;
        }
        if(result==XbGpuResult::Failed){
            ++gpuFailure;reoRetailMark("GXM TFX disabled before guest commit; replaying batch on CPU");
        }
    }
}
if(requested){hwReject[reject]+=count;
    unsigned cache=0,packet=0;for(unsigned i=0;i<count;++i){cache+=meshOrigin[i]==2;packet+=meshOrigin[i]==1;}
    xc::cacheFallback+=cache;xc::packetFallback+=packet;
}

if(xbResidentMode())xbCpuBoundary(context,gs->m_prim,x0,y0,geometry?x1+1:0,geometry?y1+1:0,0,reject,gs->m_texclut);
