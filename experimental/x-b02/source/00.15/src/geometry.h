#pragma once
#include <cstdint>
struct XbTriangleVertex {float x,y;uint32_t rgb;float u,v;};
struct XbTextureView {const uint32_t* pixels;unsigned width,height;uint64_t revision;bool clampU,clampV;unsigned rawStart=0,rawBytes=0,paletteStart=0,paletteBytes=0;};
const uint32_t* xbTriangleScene(const XbTriangleVertex*,unsigned triangles,int width,int height,const XbTextureView*);
bool xbFastGeometry();
bool xbGpuGeometry();
bool xbCoarseTexture();
bool xbQualifyHardware();

enum class XbBoundary { Target, Texture, Palette, Transfer, CpuDraw, Display, Event, Capacity, Arena, Window, Reset, Count };
bool xbResidentMode();
bool xbResidentOverlap(unsigned byteOffset,unsigned size);
void xbResidentFlush(XbBoundary);

bool xbResidentWriteHazard(unsigned,unsigned);

bool xbFlagCpuSprites();
