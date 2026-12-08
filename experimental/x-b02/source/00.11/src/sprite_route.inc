    if(xbRasterEnabled() && !rasterQuarantined.load(std::memory_order_relaxed)){
        const auto route=[&]() -> bool {
            const auto fallback=[&](Reject why){reject(why,spritePixels);rasterBarrier();return false;};
            if(!xbIsGsWorker())return fallback(Owner);
            int w=drawX1-drawX0+1,h=drawY1-drawY0+1;
            if(spritePixels<1024||w<=0||h<=0||w>xbWidth||h>xbHeight)return fallback(Size);
            const bool hybrid=activeOps&&pixelDepthOrDate;
            const auto depthReason=!ops.date?Depth:(ops.zte&&(ops.cmp!=1||ops.depthWrite()))?Both:Date;
            if(pixelDepthOrDate&&!hybrid)return fallback(depthReason);
            // Prove all destination words valid for the direct commit path.
            uint64_t endPage=uint64_t(ctx.frame.fbp)+uint64_t(drawY1/32)*fbWidthBlocks+drawX1/64+1;
            if((!fastFrame&&!(hybrid&&ctx.frame.psm<=1))||drawX0<0||drawY0<0||unsigned(drawX1)>=fbWidthBlocks*64||
               endPage*8192>gs->m_vramSize)return fallback(Surface);

            int tw=0,th=0,u0=0,vv0=0,u1=0,vv1=0,sx=1,sy=1;
            if(gs->m_prim.tme){
                const auto& tex=ctx.tex0;
                if(!gs->m_prim.fst||!(tex.psm==GS_PSM_CT32||tex.psm==GS_PSM_CT24||
                   tex.psm==GS_PSM_T8||tex.psm==GS_PSM_T4))return fallback(Mapping);
                u0=v0.u>>4;u1=v1.u>>4;vv0=v0.v>>4;vv1=v1.v>>4;
                tw=std::abs(u1-u0);th=std::abs(vv1-vv0);
                if(!tw||!th||tw>1024||th>512||spanX%tw||spanY%th)return fallback(Mapping);
                sx=spanX/tw;sy=spanY/th;
                // These pixel centers survive the reference's 1/16 UV rounding exactly.
                auto exact=[](int scale){return scale==1||scale==2||scale==4||scale==8;};
                if(!exact(sx)||!exact(sy)||(tex1UsesLinearFilter(ctx.tex1)&&(sx!=1||sy!=1)))
                    return fallback(Mapping);
                if(hybrid&&ops.depthWrite()&&!spriteTextureDepthParallelSafe(ctx,gs->m_texclut,
                    gs->m_vramSize,drawX0,drawY0,drawX1,drawY1,u0,vv0,u1,vv1))return fallback(Alias);
                if(tex.psm==GS_PSM_T8||tex.psm==GS_PSM_T4){
                    if(!spriteTextureDepthParallelSafe(ctx,gs->m_texclut,gs->m_vramSize,
                        drawX0,drawY0,drawX1,drawY1,u0,vv0,u1,vv1))return fallback(Alias);
                }else{
                    // Bound every resolved source page, including TBP block spill.
                    auto u=triangleTextureDomain(ctx.clamp,false,tex.tw),v=triangleTextureDomain(ctx.clamp,true,tex.th);
                    unsigned stride=std::max(1u,unsigned(tex.tbw));
                    uint64_t base=tex.tbp0>>5;
                    TriangleByteRange reads{(base+v.first/32*stride+u.first/64)*8192,
                        (base+v.second/32*stride+u.second/64+1+((tex.tbp0&31)!=0))*8192};
                    uint64_t first=uint64_t(ctx.frame.fbp)+drawY0/32*fbWidthBlocks+drawX0/64;
                    if(reads.overlaps({first*8192,endPage*8192}))return fallback(Alias);
                }
                // A new texture may consume any preceding draw's destination.
                flushSprites();
            }
            if(batch.count==xbBatchMax||batch.height+h>xbHeight)flushSprites();
            if(ps2GsWorkerStopRequested())return true;
            if(rasterQuarantined.load(std::memory_order_relaxed))return false;
            auto& j=batch.draws[batch.count];
            j.modulate=false;j.texels.clear();j.top=batch.height;j.width=w;j.height=h;
            j.u0=j.v0=j.u1=j.v1=0.5f;
            j.color=uint32_t(r)|(uint32_t(g)<<8)|(uint32_t(b)<<16)|(uint32_t(a)<<24);
            if(tw){
                auto begin=sceKernelGetProcessTimeWide();
                int dx=drawX0-unclippedX0, dy=drawY0-unclippedY0;
                int firstX=dx/sx, lastX=(dx+w-1)/sx;
                int firstY=dy/sy, lastY=(dy+h-1)/sy;
                int left=u1>u0?u0+firstX:u0-1-lastX;
                int top=vv1>vv0?vv0+firstY:vv0-1-lastY;
                j.texWidth=lastX-firstX+1;j.texHeight=lastY-firstY+1;
                j.texels.resize(j.texWidth*j.texHeight);
                j.modulate=ctx.tex0.tfx==0 && ctx.tex0.tcc!=0;
                if(!j.modulate)j.color=~0u;
                bool directTexture=ctx.tex0.psm==GS_PSM_CT32 || ctx.tex0.psm==GS_PSM_CT24;
                for(int y=0;y<j.texHeight;++y)for(int x=0;x<j.texWidth;++x){
                    int u=left+x,v=top+y;
                    uint32_t p;
                    if(directTexture){
                        const auto& tex=ctx.tex0;
                        int tu=resolveTextureCoordinate(u,1<<tex.tw,ctx.clamp,false);
                        int tv=resolveTextureCoordinate(v,1<<tex.th,ctx.clamp,true);
                        p=applyTexa(gs->m_texa,tex.psm,readTexelPSMCT32(gs,tex.tbp0,tex.tbw,tu,tv));
                    }else p=sampleTexture(gs,0,0,1,uint16_t(u*16+8),uint16_t(v*16+8));
                    if(!j.modulate){
                        auto c=combineTexture(ctx.tex0,r,g,b,a,p,p>>8,p>>16,p>>24);
                        p=uint32_t(c.r)|(uint32_t(c.g)<<8)|(uint32_t(c.b)<<16)|(uint32_t(c.a)<<24);
                    }
                    j.texels[y*j.texWidth+x]=p;
                }
                j.u0=float(dx-firstX*sx)/(j.texWidth*sx);j.u1=float(dx+w-firstX*sx)/(j.texWidth*sx);
                j.v0=float(dy-firstY*sy)/(j.texHeight*sy);j.v1=float(dy+h-firstY*sy)/(j.texHeight*sy);
                if(u1<u0){j.u0=1-j.u0;j.u1=1-j.u1;}
                if(vv1<vv0){j.v0=1-j.v0;j.v1=1-j.v1;}
                stats.decodeUs+=sceKernelGetProcessTimeWide()-begin;
            }
            batch.destinations[batch.count]={gs->m_vram,gs->m_vramSize,fbBlock,fbWidthBlocks,drawX0,drawY0,ctx,fastAbe,fastPabe,v1.z,
                sx,sy,(drawX0-unclippedX0)%sx,(drawY0-unclippedY0)%sy,u1<u0,vv1<vv0};
            measured.path=Gpu;
            ++batch.count;batch.height+=h;
            if(!packetDepth)flushSprites();
            return true;
        };
        if(route()||ps2GsWorkerStopRequested())return;
    }
