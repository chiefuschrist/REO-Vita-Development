// Worker-owned immutable GPU geometry. Holds complete source keys in main RAM;
// mapping slots are append-only so queued draws can retain their original pointers.
struct BufferKey {
    int ox,oy,x,y,w,h,tw,th;
    unsigned mask,count;
    uint64_t smooth;
    bool operator==(const BufferKey&) const=default;
};
struct BufferRecord {BufferKey key{};XbTri input[64];};
struct BufferSelection {bool hit=false;int slot=-1;};
struct ModelBuffers {
    std::array<BufferRecord,64> records{};
    uint64_t seen[256]{};
    unsigned allocated=0;
    MappedBlock storage{};
    bool attempted=false;
    static constexpr unsigned stride=16384;
    static_assert(3*64*(sizeof(TfxVertex)+sizeof(uint16_t))<=stride);
    BufferSelection choose(const XbHwDraw& d,unsigned zmask,TfxVertex*& vs,uint16_t*& ix){
        if(!d.count || d.count>64)return {};
        BufferKey key{d.ctx.xyoffset.ofx>>4,d.ctx.xyoffset.ofy>>4,d.x,d.y,d.w,d.h,
            d.texture?int(d.texture->width):0,d.texture?int(d.texture->height):0,zmask,d.count,0};
        uint64_t sig=1469598103934665603ull;
        for(unsigned i=0;i<d.count;++i){
            if(d.states?d.states[i].iip:d.prim.iip)key.smooth|=uint64_t(1)<<i;
            auto& v=d.triangles[i][2];uint32_t x,y;memcpy(&x,&v.x,4);memcpy(&y,&v.y,4);
            sig=(sig^(uint64_t(x)<<32)^y^v.z)*1099511628211ull;
        }
        sig=(sig^key.smooth^d.count)|1;
        unsigned bucket=(sig^(sig>>32))&255;
        static uint64_t fingerprints[64]{};
        for(unsigned i=0;i<allocated;++i){
            if(fingerprints[i]!=sig || !(records[i].key==key))continue;
            if(memcmp(records[i].input,d.triangles,d.count*sizeof(XbTri)))continue;
            attach(i,vs,ix);++xc::bufferHit;return {true,int(i)};
        }
        ++xc::bufferMiss;
        if(seen[bucket]!=sig){seen[bucket]=sig;return {};}
        if(allocated==records.size())return {};
        if(!attempted){
            attempted=true;
            if(AllocateMappedBlock("XC01 model buffers",SCE_KERNEL_MEMBLOCK_TYPE_USER_CDRAM_RW,
                  stride*64,SCE_GXM_MEMORY_ATTRIB_READ,&storage)<0)return {};
        }
        if(!storage.base)return {};
        unsigned i=allocated++;records[i].key=key;fingerprints[i]=sig;
        memcpy(records[i].input,d.triangles,d.count*sizeof(XbTri));
        attach(i,vs,ix);++xc::bufferInsert;return {false,int(i)};
    }
    void attach(unsigned i,TfxVertex*& vs,uint16_t*& ix){
        auto* p=static_cast<uint8_t*>(storage.base)+stride*i;
        vs=reinterpret_cast<TfxVertex*>(p);
        ix=reinterpret_cast<uint16_t*>(p+3*64*sizeof(TfxVertex));
    }
};
