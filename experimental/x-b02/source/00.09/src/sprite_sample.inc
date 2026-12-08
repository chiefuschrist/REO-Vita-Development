// Shared with the 00.08 reference sampler through the address, TEXA and CLUT
// helpers. Resolve each X once per sprite and each Y once per row.
struct SpriteTap {int lo,hi;float fraction;};
SpriteTap spriteTap(float interpolated,bool fst,bool linear,int extent,uint64_t clamp,bool vertical){
    float coord=fst?clampInt(int(std::lround(interpolated*16.0f)),0,65535)*(1.0f/16):
                    (interpolated/float(extent))*float(extent);
    if(linear)coord-=0.5f;
    int base=int(std::floor(coord));
    int a=resolveTextureCoordinate(base,extent,clamp,vertical);
    float fraction=linear?coord-float(base):0.f;
    return {a,fraction?resolveTextureCoordinate(base+1,extent,clamp,vertical):a,fraction};
}
uint32_t spriteBilerp(uint32_t a,uint32_t b,uint32_t c,uint32_t d,float fx,float fy,bool fixed){
    if(fixed){
        // FST weights are multiples of 1/16. Two independent 16-bit lanes
        // hold at most 255*256 + 128, including the reference's half-up rounding.
        uint32_t x=uint32_t(fx*16),y=uint32_t(fy*16);
        auto lanes=[&](unsigned shift){
            constexpr uint32_t mask=0x00ff00ff;
            auto pair=[&](uint32_t p){return (p>>shift)&mask;};
            uint32_t top=pair(a)*(16-x)+pair(b)*x,bot=pair(c)*(16-x)+pair(d)*x;
            return (((top*(16-y)+bot*y+0x00800080)>>8)&mask)<<shift;
        };
        return lanes(0)|lanes(8);
    }
    uint32_t p=0;
    for(unsigned i=0;i<32;i+=8)p|=uint32_t(lerpChannel(a>>i,b>>i,c>>i,d>>i,fx,fy))<<i;
    return p;
}
