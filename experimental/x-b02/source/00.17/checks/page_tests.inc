#include "../src/seed_pages.h"
void pageTests(){
    auto ram=memory();
    GSContext c{};c.frame={3,10,GS_PSM_CT32,0};c.zbuf=225;c.test=(1<<16)|(2<<17);
    GSPrimReg p{};XbHwDraw d{ram.data(),unsigned(ram.size()),c,p,false,nullptr,0,64,32,512,128,nullptr};
    XbDirtyTiles tiles;for(auto& row:tiles.rows)row=0xffff;
    std::vector<XbDepthPage> cacheData(128);XbSeedCache cache{cacheData.data()};
    std::vector<uint32_t> color(520*128),out(520*128);std::vector<float> depth(520*128);
    std::vector<uint8_t> stencil(520*128,17);
    for(unsigned k=0;k<5;++k){
        if(k==2)ram[hwZOffset(d,d.x+3,d.y+9)+1]^=71;
        if(k==3)c.zbuf|=1ull<<24;
        if(k==4)c.frame.fbp=112;
        XbSeedCounts n;assert(xbSeedPages(d,tiles,true,true,color.data(),520,depth.data(),stencil.data(),520,cache,n));
        assert(n.hits==(k==1 || k==4?32:k==2?31:0) && n.misses+n.hits==32);
        for(int y=0;y<d.h;++y)for(int x=0;x<d.w;++x){
            uint32_t a,z,got;memcpy(&a,ram.data()+hwColorOffset(d,d.x+x,d.y+y),4);
            memcpy(&z,ram.data()+hwZOffset(d,d.x+x,d.y+y),4);memcpy(&got,&depth[y*520+x],4);
            assert(color[y*520+x]==a && !stencil[y*520+x] && got==hwDepthWithCoverage(z&hwZMask((c.zbuf>>24)&15)));
        }
    }
    auto tiled=ram,parallel=ram;
    XbHwDraw one=d,two=d;one.ram=tiled.data();two.ram=parallel.data();
    for(int y=0;y<d.h;++y)for(int x=0;x<d.w;++x){int i=y*520+x;stencil[i]=i%5!=0;color[i]^=0x98765432;depth[i]=0.25f;}
    unsigned ca=0,cb=0;
    for(int row=0;row<4;++row){
        XbDirtyTiles part;part.rows[row]=0xffff;assert(hwResolve(one,part,color.data(),depth.data(),stencil.data(),520,ca));}
    assert(hwResolve(two,tiles,color.data(),depth.data(),stencil.data(),520,cb) && ca==cb && tiled==parallel);
    two.ram=ram.data();auto initial=ram;stencil[127*520+510]=3;
    assert(!hwResolve(two,tiles,color.data(),depth.data(),stencil.data(),520,cb) && initial==ram);
    tiles.rows[2]=1;XbSeedCounts n;assert(!xbSeedPages(d,tiles,true,true,color.data(),520,depth.data(),stencil.data(),520,cache,n));
    puts("PASS parallel 32-bit color and Z24/Z32 page imports, changed guest bytes, switched color target sharing depth, sparse fallback");
}
