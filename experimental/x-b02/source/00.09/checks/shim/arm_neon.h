// Host-only model of the small ARMv7 intrinsic subset used by sprite_ops.inc.
// Built on x86 with Clang vector operations. The Vita build uses the SDK header.
#pragma once
#include <cassert>
#include <cstdint>
#include <cstring>
using uint8x16_t=uint8_t __attribute__((ext_vector_type(16)));
using uint32x4_t=uint32_t __attribute__((ext_vector_type(4)));
using int32x4_t=int32_t __attribute__((ext_vector_type(4)));
inline uint8x16_t vreinterpretq_u8_u32(uint32x4_t a){return (uint8x16_t)a;}
inline uint32x4_t vreinterpretq_u32_s32(int32x4_t a){return (uint32x4_t)a;}
inline int32x4_t vreinterpretq_s32_u32(uint32x4_t a){return (int32x4_t)a;}
inline uint32x4_t vdupq_n_u32(uint32_t a){return {a,a,a,a};}
inline int32x4_t vdupq_n_s32(int32_t a){return {a,a,a,a};}
inline uint8x16_t vld1q_u8(const uint8_t* p){uint8x16_t v;memcpy(&v,p,16);return v;}
inline void vst1q_u8(uint8_t* p,uint8x16_t v){memcpy(p,&v,16);}
inline uint32x4_t vld1q_u32(const uint32_t* p){uint32x4_t v;memcpy(&v,p,16);return v;}
inline void vst1q_u32(uint32_t* p,uint32x4_t v){memcpy(p,&v,16);}
inline uint32x4_t vcgeq_u32(uint32x4_t a,uint32x4_t b){return (uint32x4_t)(a>=b);}
inline uint32x4_t vcgtq_u32(uint32x4_t a,uint32x4_t b){return (uint32x4_t)(a>b);}
inline uint32x4_t vceqq_u32(uint32x4_t a,uint32x4_t b){return (uint32x4_t)(a==b);}
inline uint32x4_t vbslq_u32(uint32x4_t m,uint32x4_t a,uint32x4_t b){return (a&m)|(b&~m);}
inline uint32x4_t vandq_u32(uint32x4_t a,uint32x4_t b){return a&b;}
inline uint32x4_t vorrq_u32(uint32x4_t a,uint32x4_t b){return a|b;}
inline uint8x16_t vandq_u8(uint8x16_t a,uint8x16_t b){return a&b;}
inline uint8x16_t vorrq_u8(uint8x16_t a,uint8x16_t b){return a|b;}
inline int32x4_t vmulq_s32(int32x4_t a,int32x4_t b){return a*b;}
inline int32x4_t vaddq_s32(int32x4_t a,int32x4_t b){return a+b;}
inline int32x4_t vsubq_s32(int32x4_t a,int32x4_t b){return a-b;}
inline int32x4_t vminq_s32(int32x4_t a,int32x4_t b){return a<b?a:b;}
inline int32x4_t vmaxq_s32(int32x4_t a,int32x4_t b){return a>b?a:b;}
inline uint32x4_t vshrq_n_u32(uint32x4_t a,int n){return a>>n;}
inline int32x4_t vshrq_n_s32(int32x4_t a,int n){return a>>n;}
inline uint32x4_t vshlq_u32(uint32x4_t a,int32x4_t n){
    assert(n[0]==n[1]&&n[1]==n[2]&&n[2]==n[3]);
    int shift=n[0];return shift>=0?a<<shift:a>>-shift;
}
