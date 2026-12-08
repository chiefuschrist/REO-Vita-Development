#pragma once
#include <cstdint>
#include <vector>

constexpr int xbWidth = 1024, xbHeight = 512, xbBatchMax = 16;
struct XbSprite {
    int width{}, height{}, top{};
    uint32_t color{};
    bool modulate{};
    int texWidth{}, texHeight{};
    float u0{}, v0{}, u1{}, v1{};
    std::vector<uint32_t> texels;
};
bool xbRasterEnabled();
bool xbIsGsWorker();
void xbRasterReport();
const uint32_t* xbRasterScene(const XbSprite* jobs, unsigned count);
// The source-only VitaSX2 TFX shader computes min(255,(texel * vertex) >> 7).
inline uint32_t xbModulate(uint32_t texel,uint32_t color){
    uint32_t out=0;
    for(unsigned shift=0;shift<32;shift+=8){
        unsigned channel=(((texel>>shift)&255)*((color>>shift)&255))>>7;
        out|=(channel>255?255:channel)<<shift;
    }
    return out;
}

bool xbSpriteAccel();
