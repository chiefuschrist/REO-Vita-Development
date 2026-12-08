// The reference GS stores color and depth in the same 4 MiB byte array.
// Z24 and CT24 still occupy 32-bit words. Their write-mask rules differ.
struct SpritePlane {
    uint32_t block,stride;
    unsigned format;
    bool depth;
    bool narrow() const {return format==2||format==10;}
    unsigned bytes() const {return narrow()?2:4;}
    unsigned offset(int x,int y) const {
        if(depth)return depthAddress(block,stride,format,x,y);
        return narrow()?addrPSMCT16Family(block,stride,format,x,y):
                        GSPSMCT32::addrPSMCT32(block,stride,x,y);
    }
    TriangleByteRange pages(int x,int y,int x1,int y1) const {
        unsigned ph=narrow()?64:32;
        return {8192ull*((block>>5)+(y/ph)*stride+x/64),
                8192ull*((block>>5)+(y1/ph)*stride+x1/64+1)};
    }
};
struct SolidOutput {
    uint32_t pixel,keep;
    bool depth,blend;
};
struct SpriteOps {
    uint8_t* ram;unsigned bytes;
    const GSContext& c;
    uint32_t z;
    bool abe,pabe,zte,date,generic;
    unsigned cmp,zmask;
    SpritePlane fb,zb;
    SpriteOps(uint8_t* ram,unsigned bytes,const GSContext& c,uint32_t z,bool abe,bool pabe):
        ram(ram),bytes(bytes),c(c),z(z),abe(abe),pabe(pabe),zte((c.test>>16)&1),date((c.test>>14)&1),
        generic(needsPixelDepthOrDate(c)||c.frame.psm==2||c.frame.psm==10),
        cmp(zte?(c.test>>17)&3:1),zmask(0),
        fb{GSInternal::framePageBaseToBlock(c.frame.fbp),std::max(1u,uint32_t(c.frame.fbw)),c.frame.psm,false},
        zb{uint32_t(c.zbuf&511)<<5,fb.stride,unsigned((c.zbuf>>24)&15),true}{
        zmask=zb.narrow()?0xffff:zb.format==1?0xffffff:~0u;
    }
    bool supported() const {
        auto known=[](unsigned fmt){return fmt<=2||fmt==10;};
        return known(fb.format)&&(!zte||known(zb.format))&&bytes!=0;
    }
    bool invisible() const {return (date&&fb.format==1)||cmp==0||(cmp==3&&!z);}
    bool depthWrite() const {return zte&&!(c.zbuf&(1ull<<32));}
    bool unconditional() const {
        return cmp==1||(cmp==2&&z>=zmask)||(cmp==3&&z>zmask);
    }
    SolidOutput prepare(uint32_t p) const {
        unsigned a=p>>24;
        auto alpha=classifyAlphaTest(c.test,a);
        uint32_t mask=c.frame.fbmsk;
        const uint32_t colorBits=fb.narrow()?0xffffu:fb.format==1?0xffffffu:~0u;
        if(!alpha.writeFramebuffer||(generic&&(mask&colorBits)==colorBits))mask=~0u;
        if(alpha.preserveDestinationAlpha)mask|=fb.narrow()?0x8000u:0xff000000u;
        else if((c.fba&1)&&fb.format!=1)p|=0x80000000u;
        if(fb.narrow())mask|=0xffff0000u;
        bool blend=abe&&!(pabe&&a<128);
        unsigned eq=c.alpha&255,coef=(eq>>4)&3;
        // (Cs-Cd)*128/128+Cd and (A-A)*C+Cs both reproduce Cs exactly.
        if(((eq&3)==((eq>>2)&3)&&(eq>>6)==0)||
           ((eq&0xcf)==0x44&&(coef==0?a==128:coef>=2&&((c.alpha>>32)&255)==128)))blend=false;
        return {p,mask,depthWrite()&&alpha.writeDepth,blend};
    }
    uint32_t pack(uint32_t p) const {
        return fb.narrow()?encodePSMCT16(p,p>>8,p>>16,p>>24):p;
    }
    uint32_t blendPixel(uint32_t source,uint32_t dst,unsigned rawAlpha) const {
        if(fb.narrow())dst=decodePSMCT16(dst);
        const unsigned eq=c.alpha&255;
        int factor=((eq>>4)&3)==0?rawAlpha:((eq>>4)&3)==1?dst>>24:(c.alpha>>32)&255;
        uint32_t pixel=source&0xff000000u;
        for(unsigned shift=0;shift<24;shift+=8){
            int s=(source>>shift)&255,d=(dst>>shift)&255;
            auto pick=[&](unsigned i){return i==0?s:i==1?d:0;};
            pixel|=uint32_t(clampU8(((pick(eq&3)-pick((eq>>2)&3))*factor>>7)+pick(eq>>6)))<<shift;
        }
        return pixel;
    }
    struct Location {uint32_t fo,zo,old;};
    bool locate(int x,int y,Location& loc) const {
        loc.fo=fb.offset(x,y);loc.old=loc.zo=0;
        unsigned n=fb.bytes();
        if(loc.fo+n>bytes)return false;
        if(date||abe||c.frame.fbmsk||(c.test&1))memcpy(&loc.old,ram+loc.fo,n);
        if(date && (((loc.old>>(8*n-1))&1)!=((c.test>>15)&1)))return false;
        if(zte&&generic){
            unsigned off=zb.offset(x,y);
            loc.zo=(bytes&(bytes-1))==0?off&(bytes-1):off%bytes;
            if(loc.zo+zb.bytes()>bytes)return false;
            if(!unconditional()){
                uint32_t d=0;memcpy(&d,ram+loc.zo,zb.bytes());d&=zmask;
                if(cmp==0||(cmp==2?z<d:z<=d))return false;
            }
        }
        return true;
    }
    void store(const Location& loc,const SolidOutput& out,unsigned rawAlpha) const {
        unsigned n=fb.bytes(),old=loc.old,fo=loc.fo;
        if(out.depth)memcpy(ram+loc.zo,&z,zb.format==1?3:zb.bytes());
        if(out.keep==~0u)return;
        uint32_t p=pack(out.blend?blendPixel(out.pixel,old,rawAlpha):out.pixel);
        p=(old&out.keep)|(p&~out.keep);
        memcpy(ram+fo,&p,n);
    }
    void pixel(int x,int y,const SolidOutput& out,unsigned rawAlpha) const {
        Location loc;
        if(locate(x,y,loc))store(loc,out,rawAlpha);
    }
};

// A complete GS block is 256 contiguous bytes. The alignment proof is local
// to each plane, so a CT32 framebuffer may be paired with a Z16S depth buffer.
template<class Word>
void fillPlane(uint8_t* ram,const SpritePlane& plane,int x0,int y0,int x1,int y1,Word value,Word keep){
    const int bw=256/(8*sizeof(Word));
    const Word fixed=value&~keep;
    for(int by=y0&~7;by<=y1;by+=8){
        for(int bx=x0&~(bw-1);bx<=x1;bx+=bw){
            if(bx>=x0&&by>=y0&&bx+bw-1<=x1&&by+7<=y1){
                auto* words=reinterpret_cast<Word*>(ram+plane.offset(bx,by));
                if(!keep)std::fill_n(words,256/sizeof(Word),value);
                else {
#if defined(__ARM_NEON)
                    uint32_t m=keep,v=fixed;
                    if(sizeof(Word)==2){m|=m<<16;v|=v<<16;}
                    auto keepBytes=vreinterpretq_u8_u32(vdupq_n_u32(m));
                    auto fixedBytes=vreinterpretq_u8_u32(vdupq_n_u32(v));
                    auto* dst=reinterpret_cast<uint8_t*>(words);
                    for(unsigned i=0;i<256;i+=16)
                        vst1q_u8(dst+i,vorrq_u8(vandq_u8(vld1q_u8(dst+i),keepBytes),fixedBytes));
#else
                    for(unsigned i=0;i<256/sizeof(Word);++i)words[i]=(words[i]&keep)|fixed;
#endif
                }
            }else for(int y=std::max(y0,by);y<=std::min(y1,by+7);++y)
                for(int x=std::max(x0,bx);x<=std::min(x1,bx+bw-1);++x){
                    auto* address=ram+plane.offset(x,y);Word old=0;
                    if(keep)memcpy(&old,address,sizeof old);
                    Word p=(old&keep)|fixed;memcpy(address,&p,sizeof p);
                }
        }
    }
}
void fillRect(uint8_t* ram,const SpritePlane& plane,int x,int y,int x1,int y1,uint32_t p,uint32_t mask){
    if(plane.narrow())fillPlane<uint16_t>(ram,plane,x,y,x1,y1,p,mask);
    else fillPlane<uint32_t>(ram,plane,x,y,x1,y1,p,mask);
}

// Z32/24 and CT32/24 use identical word order inside a block. Test 64
// contiguous pairs even when the two PS2 page/block addresses differ.
void conditionalBlock(uint32_t* color,uint32_t* depth,const SpriteOps& ops,const SolidOutput& out,unsigned rawAlpha){
    uint32_t alphaBit=uint32_t((ops.c.test>>15)&1)<<31;
#if defined(__ARM_NEON)
    const auto z=vdupq_n_u32(ops.z),zm=vdupq_n_u32(ops.zmask);
    for(int i=0;i<64;i+=4){
        auto c=vld1q_u32(color+i),d=depth?vld1q_u32(depth+i):vdupq_n_u32(0),dz=vandq_u32(d,zm);
        auto pass=ops.cmp==1?vdupq_n_u32(~0u):ops.cmp==2?vcgeq_u32(z,dz):vcgtq_u32(z,dz);
        if(ops.date)pass=vandq_u32(pass,vceqq_u32(vandq_u32(c,vdupq_n_u32(0x80000000u)),vdupq_n_u32(alphaBit)));
        if(out.depth)vst1q_u32(depth+i,vbslq_u32(vandq_u32(pass,zm),z,d));
        if(out.keep==~0u)continue;
        auto result=vdupq_n_u32(out.pixel);
        if(out.blend){
            unsigned eq=ops.c.alpha&255,coef=(eq>>4)&3;
            auto factor=coef==1?vreinterpretq_s32_u32(vshrq_n_u32(c,24)):
                vdupq_n_s32(coef==0?rawAlpha:unsigned((ops.c.alpha>>32)&255));
            result=vandq_u32(result,vdupq_n_u32(0xff000000u));
            for(int shift=0;shift<24;shift+=8){
                auto src=vdupq_n_s32((out.pixel>>shift)&255);
                auto dst=vreinterpretq_s32_u32(vandq_u32(vshlq_u32(c,vdupq_n_s32(-shift)),vdupq_n_u32(255)));
                auto pick=[&](unsigned sel){return sel==0?src:sel==1?dst:vdupq_n_s32(0);};
                auto diff=vsubq_s32(pick(eq&3),pick((eq>>2)&3));
                auto channel=vaddq_s32(vshrq_n_s32(vmulq_s32(diff,factor),7),pick(eq>>6));
                channel=vminq_s32(vmaxq_s32(channel,vdupq_n_s32(0)),vdupq_n_s32(255));
                result=vorrq_u32(result,vshlq_u32(vreinterpretq_u32_s32(channel),vdupq_n_s32(shift)));
            }
        }
        vst1q_u32(color+i,vbslq_u32(vandq_u32(pass,vdupq_n_u32(~out.keep)),result,c));
    }
#else
    for(int i=0;i<64;++i){
        uint32_t c=color[i],d=depth?depth[i]:0;
        uint32_t dz=d&ops.zmask;
        bool pass=(!ops.date||((c^alphaBit)&0x80000000u)==0) &&
            (ops.cmp==1||(ops.cmp==2?ops.z>=dz:ops.z>dz));
        if(pass){
            if(out.depth)depth[i]=(d&~ops.zmask)|(ops.z&ops.zmask);
            if(out.keep!=~0u){
                uint32_t p=out.blend?ops.blendPixel(out.pixel,c,rawAlpha):out.pixel;
                color[i]=(c&out.keep)|(p&~out.keep);
            }
        }
    }
#endif
}
