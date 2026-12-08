#pragma once
#include <cstdint>
struct XbTriangleVertex {float x,y;uint32_t rgb;float u,v;};
struct XbTextureView {const uint32_t* pixels;unsigned width,height;uint64_t revision;bool clampU,clampV;};
const uint32_t* xbTriangleScene(const XbTriangleVertex*,unsigned triangles,int width,int height,const XbTextureView*);
bool xbFastGeometry();
bool xbGpuGeometry();
bool xbCoarseTexture();
bool xbQualifyHardware();
