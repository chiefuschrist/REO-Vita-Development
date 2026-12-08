#include "triangle_texture.inc"
#include "hw_route.inc"
// A packet owns its state until the next existing GS barrier. Rejected
// batches have no guest writes and replay in their original order.
if(homogeneous && geometry && xbGpuGeometry() && xbIsGsWorker() && !gpuFailure.load() && count>=4 && count<=64 &&
   context.frame.psm==GS_PSM_CT32 && context.frame.fbw &&
   !gs->m_prim.fge && !gs->m_prim.aa1 &&
   x0>=0 && y0>=0 && x1>=x0 && y1>=y0 &&
   x1<int(context.frame.fbw)*64 && x1-x0+1<=xbWidth && y1-y0+1<=xbHeight &&
   uint64_t(context.frame.fbp+unsigned(y1/32)*context.frame.fbw+unsigned(x1/64)+1)*8192<=gs->m_vramSize &&
   work>=512 && uint64_t(x1-x0+1)*(y1-y0+1)<=work*2){
    std::array<XbTriangleVertex,192> vertices;
    int alpha=-1;
    bool valid=true;
    const bool depthEnabled=(context.test>>16)&1;
    const unsigned depthTest=depthEnabled?(context.test>>17)&3:1;
    const bool depthWrite=depthEnabled && !(context.zbuf&(1ull<<32));
    const bool useZ=depthWrite || depthTest>1;
    const unsigned zfmt=(context.zbuf>>24)&15, zmask=zfmt==1?0xffffffu:~0u;
    const uint32_t z=std::min(batch.triangles[0][0].z,zmask);
    const bool date=(context.test>>14)&1,datm=(context.test>>15)&1;
    // The serial interpolator can truncate a nominally constant Gouraud
    // alpha by one. Reject state whose subsequent tests depend on that bit.
    if(gs->m_prim.iip && ((context.test&1) || date || gs->m_prim.abe))valid=false;
    if(!depthTest || (depthEnabled && zfmt>1))valid=false;
    if(useZ && !spriteDepthParallelSafe(context,gs->m_vramSize,x0,y0,x1,y1))valid=false;
    const auto& tex=context.tex0;
    if(gs->m_prim.tme && (tex.tw<3 || tex.th<3 || tex.tw>7 || tex.th>7 || !tex.tbw ||
       (tex.psm!=GS_PSM_CT32 && tex.psm!=GS_PSM_CT24 && tex.psm!=GS_PSM_T4 && tex.psm!=GS_PSM_T8) ||
       (context.clamp&10) || (!xbCoarseTexture() && tex1UsesLinearFilter(context.tex1)) || tex.tfx>1))valid=false;
    for(unsigned i=0;i<count && valid;++i){
        const auto& tri=batch.triangles[i];
        if(gs->m_prim.tme && !triangleBatchSafe(context,gs->m_prim,tri.data(),gs->m_texclut,
                                                gs->m_vramSize,x0,y0,x1,y1)){valid=false;break;}
        for(unsigned j=0;j<3;++j){
            const auto& v=tri[j];
            if(useZ && v.z!=batch.triangles[0][0].z){valid=false;break;}
            const auto& shade=gs->m_prim.iip?v:tri[2];
            unsigned r=shade.r,g=shade.g,b=shade.b,a=shade.a;
            float u=.5f,tv=.5f;
            if(gs->m_prim.tme){
                u=gs->m_prim.fst?float(v.u)/(16*(1u<<tex.tw)):v.s/fabsQ(v.q);
                tv=gs->m_prim.fst?float(v.v)/(16*(1u<<tex.th)):v.t/fabsQ(v.q);
                if(tex.tfx==1){r=g=b=255;}
                else{
                    if(std::max({r,g,b})>128u){valid=false;break;}
                    r=(r*255+64)/128;g=(g*255+64)/128;b=(b*255+64)/128;
                }
            }
            if(alpha<0)alpha=a;
            if(a!=unsigned(alpha)){valid=false;break;}
            // A strict comparison with a Z write leaves the first passing
            // color at an overlapping pixel when every primitive has equal Z.
            const unsigned order=depthWrite&&depthTest==3?count-1-i:i;
            vertices[order*3+j]={v.x-ofx-x0,v.y-ofy-y0,0xff000000u|r|(g<<8)|(b<<16),u,tv};
        }
    }
int textureAlpha=-1;
    XbTextureView texture{};const XbTextureView* view=nullptr;
    if(valid && gs->m_prim.tme){valid=decodeTexture(texture,textureAlpha);view=&texture;}
    if(valid && view && tex.tcc){
        if(textureAlpha<0)valid=false;
        else alpha=tex.tfx==1?textureAlpha:std::min(255,(alpha*textureAlpha)>>7);
    }
    if(valid && !passesAlphaTest(context.test,alpha))valid=false;
    if(valid && gs->m_prim.abe && !(gs->m_pabe && alpha<128)){
        unsigned eq=context.alpha&255,coef=(eq>>4)&3;
        bool direct=((eq&3)==((eq>>2)&3) && (eq>>6)==0) ||
            ((eq&0xcf)==0x44 && (coef==0?alpha==128:coef>=2&&((context.alpha>>32)&255)==128));
        if(!direct)valid=false;
    }
    if(context.fba&1)alpha|=128;
    if(date && !(context.frame.fbmsk&0x80000000u) && bool(alpha&128)!=datm)valid=false;
    if(valid){
        const uint32_t* surface=xbTriangleScene(vertices.data(),count,x1-x0+1,y1-y0+1,view);
        if(surface){
            auto start=sceKernelGetProcessTimeWide();
            for(int y=y0;y<=y1;++y)for(int x=x0;x<=x1;++x){
                const uint32_t p=surface[(y-y0)*xbWidth+x-x0];
                if(!(p>>24))continue;
                uint32_t pixel=(p&0xffffffu)|(uint32_t(alpha)<<24);
                auto offset=GSPSMCT32::addrPSMCT32(context.frame.fbp<<5,context.frame.fbw,x,y);
                uint32_t dst=0,mask=context.frame.fbmsk;
                if(date||mask)memcpy(&dst,gs->m_vram+offset,4);
                if(date && bool(dst>>31)!=datm)continue;
                if(useZ){
                    auto zo=depthAddress((context.zbuf&511)<<5,context.frame.fbw,zfmt,x,y);
                    if(depthTest>1){
                        uint32_t old;memcpy(&old,gs->m_vram+zo,4);old&=zmask;
                        if(z<old || (z==old && depthTest==3))continue;
                    }
                    if(depthWrite)memcpy(gs->m_vram+zo,&z,zfmt==1?3:4);
                }
                if(mask!=~0u){
                    pixel=(dst&mask)|(pixel&~mask);
                    memcpy(gs->m_vram+offset,&pixel,4);
                }
            }
            ++gpuBatches;gpuTriangles+=count;gpuCommitUs+=sceKernelGetProcessTimeWide()-start;
            return;
        }
        ++gpuFailure;reoRetailMark("GXM geometry disabled after detached scene failure; replaying packet on CPU");
    }
}
if(xbGpuGeometry())gpuFallback+=count;
