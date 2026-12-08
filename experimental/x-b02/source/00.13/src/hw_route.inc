// The native TFX pass imports authoritative values before hardware testing,
// then resolves only stencil-marked fragments after the packet is complete.
const bool requested=xbGpuGeometry() && xbIsGsWorker() && !gpuFailure.load();
unsigned reject=0; // batch or target extent
if(runs<=32 && xbGpuGeometry() && xbIsGsWorker() && geometry && !gpuFailure.load() && count>=2 &&
   x0>=0 && y0>=0 && x1>=x0 && y1>=y0 && x1<int(context.frame.fbw)*64 &&
   x1-x0+1<=xbWidth && y1-y0+1<=xbHeight && work>=128 &&
   uint64_t(x1-x0+1)*(y1-y0+1)<=work*6 &&
   (context.frame.psm==GS_PSM_CT32 || context.frame.psm==GS_PSM_CT24 || xbIs16(context.frame.psm)) &&
   !gs->m_prim.fge && !gs->m_prim.aa1){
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
    if(admit && gs->m_prim.tme)admit=decodeTexture(texture,alpha);
    if(admit){
        const XbHwDraw draw{gs->m_vram,gs->m_vramSize,context,gs->m_prim,gs->m_pabe!=0,
            batch.triangles.data(),count,x0,y0,x1-x0+1,y1-y0+1,gs->m_prim.tme?&texture:nullptr,batch.states.data()};
        reject=5; // device calibration or runtime failure
        auto result=xbHwDraw(draw);
        if(result==XbGpuResult::Committed){++gpuBatches;gpuTriangles+=count;return;}
        if(result==XbGpuResult::Failed){
            ++gpuFailure;reoRetailMark("GXM TFX disabled before guest commit; replaying batch on CPU");
        }
    }
}
if(requested)hwReject[reject]+=count;
