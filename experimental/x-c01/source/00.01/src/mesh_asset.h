// Included inside reo_native_static after the exact-image and memory guards.
struct MeshAsset {
    unsigned count=0, projected=0;
    alignas(16) uint8_t packed[64*248], matrix[64];
    __m128 linear[247], screen[247];
};
struct MeshBank {MeshAsset slots[16];};
inline MeshAsset* findAsset(const uint8_t* data,unsigned first,unsigned count,bool& hit){
    static thread_local std::unique_ptr<MeshBank> bank;
    if(!bank)bank.reset(new(std::nothrow) MeshBank);
    if(!bank)return nullptr;
    const uint8_t* raw=data+16*first;
    unsigned bytes=64*(count+1),hash=count;
    for(unsigned i : {0u,32u,bytes/2,bytes-16}) {
        uint32_t word;memcpy(&word,raw+i,4);hash=(hash*16777619u)^word;
    }
    auto& slot=bank->slots[(hash^(hash>>16))%16];
    hit=slot.count==count && !memcmp(slot.packed,raw,bytes);
    if(!hit){slot.count=0;slot.projected=0;memcpy(slot.packed,raw,bytes);++xc::assetMiss;}
    else ++xc::assetHit;
    if(!hit || memcmp(slot.matrix,data+3*16,64)){
        memcpy(slot.matrix,data+3*16,64);slot.projected=0;
    }
    return &slot;
}
