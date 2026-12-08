#include "model_bridge.h"
#include "mesh_upload.h"
#include "native_static_loop.h"
#include "native_rigid_loop.h"
#include "native_multibone_loop.h"
#include "oracle.h"
#include <cassert>
#include <cstdio>
#include <random>
bool xbFlag(const char*) {return true;}
using Ram=std::array<uint8_t,16384>;
struct V {float x,y,s,t,q;uint32_t z;uint8_t r,g,b,a,fog;uint16_t u,v;};
int main(){
    std::mt19937 rng(1729);
    xc::ModelBridge bridge;
    for(unsigned n:{1u,3u,99u,256u}){
        Ram buf;for(auto& b:buf)b=rng();assert(bridge.publish(buf.data(),n));
        xc::Prepared v[256];assert(bridge.take(buf.data(),n,v));
        for(unsigned i=0;i<n;++i)for(bool fog:{false,true}){
            V a{},b{};assert(v[i].apply(fog,71,17,29,a)==xc::unpackVertex(buf.data()+48*i,fog,71,17,29,b));
            assert(!memcmp(&a,&b,sizeof a));
        }
        buf[n*24]^=1;assert(!bridge.take(buf.data(),n,v));
    }
    xc::Attributes uploads;Ram raw,got,expected;
    for(auto& b:raw)b=rng();
    for(unsigned c:{2,3,4})for(unsigned vl:{0,1,2})for(unsigned stride:{1,2,4})for(bool us:{true,false}){
        if(c==4&&!vl&&stride==1)continue;
        bool hit=false;unsigned width=4>>vl;
        for(unsigned rep=0;rep<2;++rep){
            got.fill(211);expected=got;
            assert(uploads.upload(got.data(),raw.data(),31,c,vl,us,7,stride,1,hit));if(rep)assert(hit);
            for(unsigned i=0;i<31;++i)for(unsigned j=0;j<c;++j){
                uint32_t v=0;memcpy(&v,raw.data()+(c*i+j)*width,width);
                if(!us && width==1)v=int8_t(v);if(!us && width==2)v=int16_t(v);
                memcpy(expected.data()+(7+i*stride)*16+j*4,&v,4);
            }
            assert(got==expected);
        }
    }
    unsigned accepted[3]{};
    for(unsigned kind=0;kind<3;++kind)for(unsigned pass=0;pass<12;++pass){
        Ram a,b;float one=1.f;
        for(unsigned i=0;i<a.size();i+=4)memcpy(a.data()+i,&one,4);
        VU1State g{};for(auto& vec:g.vf)for(float& f:vec)f=1;
        g.vf[0][0]=g.vf[0][1]=g.vf[0][2]=0;g.q=g.p=g.i=1;
        g.vi[4]=300;g.vi[5]=80;g.vi[7]=4;g.vi[6]=kind;
        g.pc=kind==0?0x260:kind==1?0x348:0x760;
        if(pass/3==1)a[16*86]^=16;
        if(pass/3==2)a[16*3]^=16;
        if(pass/3==3)a[14000]^=16;
        b=a;auto h=g;bool p=false,q=false;unsigned j=0,k=0;
        bool x=false,y=false;
#define COMPARE(A,B) { A::Result r{};B::Result s{};x=A::executeLoop(g,a.data(),a.size(),2000,p,j,{true,true},r);y=B::executeLoop(h,b.data(),b.size(),2000,q,k,{true,true},s);if(x)assert(r.vertices==s.vertices && r.pairs==s.pairs); }
        if(!kind)COMPARE(reo_native_static,oracle_static)
        else if(kind==1)COMPARE(reo_native_rigid,oracle_rigid)
        else COMPARE(reo_native_multibone,oracle_multi)
        assert(x==y && a==b && !memcmp(&g,&h,sizeof h) && p==q && j==k);
        accepted[kind]+=x;
    }
    printf("accepted static/rigid/multi=%u/%u/%u poseHit=%u projectionHit=%u\n",accepted[0],accepted[1],accepted[2],xc::poseHit.load(),xc::projectionHit.load());
    assert(accepted[0] && accepted[1] && accepted[2] && xc::poseHit && xc::projectionHit);
    puts("PASS all VU state, 16 KiB RAM, exits and pair counts against original kernels; changed geometry/matrix and unrelated memory; vertex broker and strided attribute streams");
}
