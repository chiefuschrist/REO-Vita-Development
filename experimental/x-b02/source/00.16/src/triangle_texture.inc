// One worker-owned decoded texture. Byte comparisons include any untouched
// gaps between PS2 pages. CLUT comparison uses the actual resolved colors.
auto decodeTexture=[&](XbTextureView& texture,int& textureAlpha,bool targetAllowed=false)->bool{
    const auto& t=context.tex0;
    const unsigned w=1u<<t.tw,h=1u<<t.th;
    const bool indexed=t.psm==GS_PSM_T8||t.psm==GS_PSM_T4;
    const bool color16=t.psm==GS_PSM_CT16 || t.psm==GS_PSM_CT16S;
    const unsigned pw=indexed?128:64, ph=t.psm==GS_PSM_T4?128:(indexed||color16)?64:32;
    const unsigned pitch=indexed?std::max(1u,unsigned(t.tbw)>>1):std::max(1u,unsigned(t.tbw));
    const unsigned pageCount=(h-1)/ph*pitch+(w-1)/pw+1+unsigned((t.tbp0&31)!=0);
    const unsigned bytes=pageCount*8192u,offset=(t.tbp0>>5)*8192;
    if(w>512 || h>512 || bytes>1152*1024 || uint64_t(offset)+bytes>gs->m_vramSize)return false;
    if(targetAllowed && xbGpuFirst() && t.psm==GS_PSM_CT32){
        texture.clampU=bool(context.clamp&1);texture.clampV=bool(context.clamp&4);
        if(xbTargetTexture(t.tbp0,t.tbw,w,h,texture)){texture.rawStart=offset;texture.rawBytes=bytes;textureAlpha=-1;return true;}
    }
    if(xbResidentMode())xbReadRegion(offset,bytes,XbBoundary::Texture);
    unsigned paletteLo=~0u,paletteHi=0;
    if(xbResidentMode() && indexed){
        const bool sixteen=xbIs16(t.cpsm);
        const auto& cl=gs->m_texclut;
        unsigned pitch=cl.cbw?cl.cbw:1;
        for(unsigned i=0;i<(t.psm==GS_PSM_T4?16u:256u);++i){
            auto index=resolveClutIndex(uint8_t(i),t.csm,t.csa,t.psm);
            auto x=cl.cou+(index&15),y=cl.cov+(index>>4);
            auto addr=sixteen?addrPSMCT16Family(t.cbp,pitch,t.cpsm,x,y):GSPSMCT32::addrPSMCT32(t.cbp,pitch,x,y);
            paletteLo=std::min(paletteLo,unsigned(addr));paletteHi=std::max(paletteHi,unsigned(addr)+(sixteen?2u:4u));
        }
        xbReadRegion(paletteLo,paletteHi-paletteLo,XbBoundary::Palette);
    }
    {
        unsigned slot=0;
        bool small=bytes<=65536 && uint64_t(w)*h*4<=65536;
        bool medium=xbGpuFirst() && bytes<=262144 && uint64_t(w)*h*4<=262144;
        if(xbResidentMode() && (small || medium)){
            slot=small?1:7;
            for(unsigned i=slot;i<(small?7u:11u);++i){
                auto& e=entries[i];
                if(e.revision && e.base==t.tbp0 && e.pitch==t.tbw && e.psm==t.psm && e.w==w && e.h==h){slot=i;break;}
                if(used[i]<used[slot])slot=i;
            }
        }
        used[slot]=++decodedClock;
        auto& cache=entries[slot];
        std::array<uint32_t,256> palette;
        unsigned colors=t.psm==GS_PSM_T4?16:t.psm==GS_PSM_T8?256:0;
        for(unsigned i=0;i<colors;++i)
            palette[i]=lookupCLUT(gs,i,t.cbp,t.cpsm,t.csm,t.csa,t.psm);
        unsigned texaKey=gs->m_texa.ta0|(unsigned(gs->m_texa.ta1)<<8)|(unsigned(gs->m_texa.aem)<<16);
        bool hit=cache.texaKey==texaKey && cache.revision && cache.base==t.tbp0 && cache.pitch==t.tbw &&
            cache.psm==t.psm && cache.w==w && cache.h==h &&
            memcmp(cache.raw.data(),gs->m_vram+offset,bytes)==0 &&
            memcmp(cache.palette.data(),palette.data(),colors*4)==0;
        if(hit)++texHits;
        else{
            auto begin=sceKernelGetProcessTimeWide();
            if(cache.revision)++texInvalid;
            cache.revision=++revision;
            cache.raw.resize(bytes);cache.decoded.resize(w*h);
            cache.base=t.tbp0;cache.pitch=t.tbw;cache.psm=t.psm;cache.w=w;cache.h=h;cache.texaKey=texaKey;
            memcpy(cache.raw.data(),gs->m_vram+offset,bytes);
            memcpy(cache.palette.data(),palette.data(),colors*4);
            int firstAlpha=-1;bool uniform=true;
            for(unsigned y=0;y<h;++y)for(unsigned x=0;x<w;++x){
                uint32_t p;
                if(t.psm==GS_PSM_T4)p=palette[readTexelPSMT4(gs,t.tbp0,t.tbw,x,y)&15];
                else if(t.psm==GS_PSM_T8)p=palette[gs->m_vram[GSPSMT8::addrPSMT8(t.tbp0,t.tbw,x,y)]];
                else if(color16)p=applyTexa(gs->m_texa,t.psm,readTexelPSMCT16(gs,t.tbp0,t.tbw,x,y));
                else p=applyTexa(gs->m_texa,t.psm,readTexelPSMCT32(gs,t.tbp0,t.tbw,x,y));
                int a=p>>24;
                if(firstAlpha<0)firstAlpha=a;
                else if(firstAlpha!=a)uniform=false;
                cache.decoded[y*w+x]=p;
            }
            cache.alpha=uniform?firstAlpha:-1;
            ++texMiss;texDecodeUs+=sceKernelGetProcessTimeWide()-begin;
        }
        textureAlpha=cache.alpha;
        texture={cache.decoded.data(),w,h,cache.revision,bool(context.clamp&1),bool(context.clamp&4),offset,bytes,paletteHi?paletteLo:0,paletteHi?paletteHi-paletteLo:0};
        if(targetAllowed && xbGpuFirst() && xbLowCost() && textureAlpha>=0 && w>=64 && h>=64){
            texture.half=true;texture.revision|=1ull<<62;
        }
        return true;
    }
};
