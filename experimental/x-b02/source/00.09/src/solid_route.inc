    const bool accelerated=xbSpriteAccel()&&xbIsGsWorker()&&!s_noFast;
    const int width=drawX1-drawX0+1,height=drawY1-drawY0+1;
    SpriteMeasurement measured(width,height,ctx,gs->m_prim,fastPabe,v1.z);
    if(!xbSpriteAccel())measured.path=Reference;
    SpriteOps ops(gs->m_vram,gs->m_vramSize,ctx,v1.z,fastAbe,fastPabe);
    const bool activeOps=accelerated&&ops.supported();
    if(activeOps&&(ops.invisible()||!gs->m_prim.tme)){
        rasterBarrier();if(ps2GsWorkerStopRequested())return;
        uint32_t rgba=r|(uint32_t(g)<<8)|(uint32_t(b)<<16)|(uint32_t(a)<<24);
        SolidOutput out=ops.prepare(rgba);
        g_pxCalls.fetch_add(spritePixels,std::memory_order_relaxed);
        if(ops.invisible()||(!out.depth&&out.keep==~0u)){measured.path=Elided;return;}
        auto frame=ops.fb.pages(drawX0,drawY0,drawX1,drawY1);
        auto depth=ops.zb.pages(drawX0,drawY0,drawX1,drawY1);
        const bool valid=(reinterpret_cast<uintptr_t>(ops.ram)&3u)==0 && unsigned(drawX1)<ops.fb.stride*64u && frame.end<=ops.bytes &&
                         (!ops.zte||depth.end<=ops.bytes);
        bool separate=!ops.zte||!frame.overlaps(depth);
        if(valid&&ops.unconditional()&&!ops.date&&!out.blend&&
            (separate||!out.depth||out.keep==~0u)){
            if(out.depth)fillRect(ops.ram,ops.zb,drawX0,drawY0,drawX1,drawY1,ops.z,~ops.zmask);
            if(out.keep!=~0u)fillRect(ops.ram,ops.fb,drawX0,drawY0,drawX1,drawY1,ops.pack(out.pixel),out.keep);
            measured.path=out.depth?(out.keep==~0u?DepthFill:DualFill):
                ((out.keep&(ops.fb.narrow()?0xffffu:~0u))?MaskedFill:ColorFill);
            return;
        }
        if(valid&&separate&&!ops.fb.narrow()&&(!ops.zte||!ops.zb.narrow())&&spritePixels>=1024){
            for(int by=drawY0&~7;by<=drawY1;by+=8)for(int bx=drawX0&~7;bx<=drawX1;bx+=8){
                if(bx>=drawX0&&by>=drawY0&&bx+7<=drawX1&&by+7<=drawY1){
                    auto* color=reinterpret_cast<uint32_t*>(ops.ram+ops.fb.offset(bx,by));
                    auto* depthWords=ops.zte?reinterpret_cast<uint32_t*>(ops.ram+ops.zb.offset(bx,by)):nullptr;
                    conditionalBlock(color,depthWords,ops,out,a);
                }else for(int y=std::max(by,drawY0);y<=std::min(by+7,drawY1);++y)
                    for(int x=std::max(bx,drawX0);x<=std::min(bx+7,drawX1);++x)ops.pixel(x,y,out,a);
            }
            measured.path=TestedBlocks;return;
        }
        for(int y=drawY0;y<=drawY1;++y)for(int x=drawX0;x<=drawX1;++x)ops.pixel(x,y,out,a);
        measured.path=spritePixels<1024?SmallSolid:OrderedSolid;return;
    }
