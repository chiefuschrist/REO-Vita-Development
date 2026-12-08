// An axis-aligned integer sprite is two flat triangles with endpoint UV.
// Guest display-source selection above this hook has already executed.
if(!replayingResidentSprite && xbResidentMode() && xbIsGsWorker() && !xbFlagCpuSprites() && xbJoiningTarget(ctx) && !gs->m_prim.tme &&
   spritePixels>=1024 && v0.x<v1.x && v0.y<v1.y && v0.x==std::floor(v0.x) && v1.x==std::floor(v1.x) &&
   v0.y==std::floor(v0.y) && v1.y==std::floor(v1.y) && ctx.frame.psm==GS_PSM_CT32 && ctx.frame.fbw &&
   drawX1<int(ctx.frame.fbw)*64 && drawX1-drawX0+1<=xbWidth && drawY1-drawY0+1<=xbHeight &&
   xbSinglePassTest(ctx)>0 &&
   (!(ctx.test&(1u<<16)) || (((ctx.test>>17)&3)!=0 &&
    (((ctx.zbuf>>24)&15)<=1 || xbIs16((ctx.zbuf>>24)&15)))) && !(gs->m_prim.fge || gs->m_prim.aa1) &&
   (!gs->m_prim.tme || (gs->m_prim.fst && !((v0.u|v1.u|v0.v|v1.v)&15) && !(ctx.clamp&10) &&
    ctx.tex0.tw>=3 && ctx.tex0.tw<=9 && ctx.tex0.th<=9 && ctx.tex0.tbw &&
    (ctx.tex0.psm<=2 || ctx.tex0.psm==GS_PSM_CT16S || ctx.tex0.psm==GS_PSM_T4 || ctx.tex0.psm==GS_PSM_T8)))){
    GSVertex tl=v1,tr=v1,bl=v1,br=v1;
    tl.x=bl.x=v0.x;tl.y=tr.y=v0.y;
    tl.u=bl.u=v0.u;tl.v=tr.v=v0.v;
    tl.q=tr.q=bl.q=br.q=1;
    XbTri tris[2]={{tl,tr,bl},{bl,tr,br}};
    auto prim=gs->m_prim;prim.iip=false;
    if(triangleBatchSafe(ctx,prim,tris[0].data(),gs->m_texclut,gs->m_vramSize,drawX0,drawY0,drawX1,drawY1,true)){
        const auto& context=ctx;
#include "triangle_texture.inc"
        XbTextureView tex{};int alpha=-1;
        if(!prim.tme || decodeTexture(tex,alpha)){
            XbDrawState state[2]={{ctx.alpha,ctx.fba,false,prim.abe},{ctx.alpha,ctx.fba,false,prim.abe}};
            XbHwDraw d{gs->m_vram,gs->m_vramSize,ctx,prim,gs->m_pabe,tris,2,drawX0,drawY0,
                       drawX1-drawX0+1,drawY1-drawY0+1,prim.tme?&tex:nullptr,state,gs,gs->m_texa,gs->m_texclut};
            d.replay=[](const XbHwDraw& j){
                auto* g=j.owner;const auto prim=g->m_prim;g->m_prim=j.prim;
                auto& c=g->activeContext();const auto ctx=c;const auto texa=g->m_texa;const auto clut=g->m_texclut;
                const bool pabe=g->m_pabe,preferred=g->m_hasPreferredDisplaySource;
                const auto prefSource=g->m_preferredDisplaySourceFrame;const auto prefDest=g->m_preferredDisplayDestFbp;
                GSVertex saved[]={g->m_vtxQueue[0],g->m_vtxQueue[1]};
                c=j.ctx;g->m_texa=j.texa;g->m_texclut=j.clut;g->m_pabe=j.pabe;
                g->m_vtxQueue[0]=j.triangles[0][0];g->m_vtxQueue[1]=j.triangles[1][2];
                replayingResidentSprite=true;g->m_rasterizer.drawSprite(g);replayingResidentSprite=false;
                g->m_vtxQueue[0]=saved[0];g->m_vtxQueue[1]=saved[1];
                g->m_hasPreferredDisplaySource=preferred;g->m_preferredDisplaySourceFrame=prefSource;g->m_preferredDisplayDestFbp=prefDest;
                c=ctx;g->m_prim=prim;g->m_texa=texa;g->m_texclut=clut;g->m_pabe=pabe;
            };
            if(xbHwDraw(d)==XbGpuResult::Committed)return;
        }
    }
}
if(!replayingResidentSprite && xbResidentMode())xbCpuBoundary(ctx,gs->m_prim,drawX0,drawY0,drawX1+1,drawY1+1,1,6,gs->m_texclut);
