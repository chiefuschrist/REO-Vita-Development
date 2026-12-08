
int main(){
    PS2Runtime ref,fast;setup(ref);setup(fast);xbInstallWalks(fast);
    const unsigned root=0x1000;
    std::vector<uint8_t> image(4<<20,0);
    auto put=[&](unsigned p,uint32_t v){memcpy(image.data()+p,&v,4);};
    put(root+4,79);
    unsigned p=root+12;
    for(unsigned i=0;i<79;++i){
        unsigned start=p,type=i==75?0xc0000:i==77?5:(i%3==0?42:4);
        put(start,type);p=start+12;
        if(type==0xc0000){
            for(unsigned row=0;row<143;++row){
                unsigned count=row%7+1;put(p,count);p+=4+count*8;
            }
        }else if(type==5){
            put(start+4,101);
            for(unsigned row=0;row<101;++row){
                unsigned base=p;p+=12;
                for(unsigned j=0;j<91;++j){
                    unsigned n=(j%3)+1;put(p,n|((j&1)<<31));p+=4;
                    for(unsigned k=0;k<n;++k){put(p,j+k+row);p+=4;}
                }
                put(base+8,p-base);
            }
        }else p+=i%5*4;
        put(start+8,p-start);
    }
    unsigned cases=0;
    auto check=[&](unsigned pc,int a1,int a2,int a3){
        auto a=image,b=image;R5900Context r{},f{};
        for(unsigned i=1;i<32;++i)r.r[i]=Quad(0xfeacb7+i)<<64|0x87654321u;
        r.pc=pc;r.r[4]=root;r.r[5]=uint64_t(int64_t(a1));r.r[6]=uint64_t(int64_t(a2));r.r[7]=uint64_t(int64_t(a3));
        r.r[29]=0xf3000;r.r[31]=0x7770;f=r;
        ref.lookupFunction(pc)(a.data(),&r,&ref);fast.lookupFunction(pc)(b.data(),&f,&fast);
        assert(r.pc==f.pc&&r.pc==0x7770&&r.branch_pc==f.branch_pc&&r.in_delay_slot==f.in_delay_slot);
        assert(!memcmp(r.r,f.r,sizeof r.r));assert(a==b);++cases;
    };
    for(int n:{-1,0,1,2,4,10,25,64,75,78,80}){
        for(int tag:{-1,42,4,0xc0000,6})check(0x1d5c30,tag,n,0);
        check(0x1d62e0,n,0,0);
        for(int j:{0,2,6,9})check(0x1d6340,n,j,0);
        for(int j:{0,1,17,77}){check(0x1d6020,n,j,0);check(0x1d5f70,n,j,0);check(0x1d60e0,n,j,2);}
    }
    // Sorted 16-byte heap descriptors. Vary direction, vacancy and gap size.
    const unsigned table=0x4000, slots=170;
    for(unsigned dir:{0u,1u})for(unsigned gap:{0u,3u,70u,168u}){
        put(root,slots);put(root+8,table);put(root+12,dir);put(root+16,0x60000);
        put(root+20,0x20000);put(root+24,16);put(root+28,0);put(root+36,0);
        for(unsigned i=0;i<slots;++i){
            unsigned pos=dir?i:slots-1-i;
            put(table+i*16,0x30000+pos*32+(pos>=gap?256:0));
            put(table+i*16+4,i==slots-1?0:32);
            put(table+i*16+12,(i?i-1:65535)|((i>=slots-2?65535:i+1)<<16));
        }
        check(0x15f7a0,0,0,0);
        put(table+16*(slots-1),0x30000+(slots/2)*32+8);
        check(0x15f810,slots-1,0,0);
        if(dir)check(0x15f110,96,0,0);
    }
    for(int n:{-5,0,1,2,4,64,1024,1025,2371})check(0x1dc480,0x4519,n,0);
    unsigned src=0x55000;put(root+20,src);
    for(unsigned i=0;i<4096;i+=4)put(src+i,0x13791e + i);
    for(unsigned len:{0,3,4,8,12,30,97,256,1033,2500}){put(src+24,len);check(0x1d3a10,0,0,0);}
    for(unsigned i=0;i<250;++i)put(root+20+i*16+8,16);
    for(int n:{-1,0,1,2,63,64,65,170})check(0x1d72c0,n,0,0);
    put(0x33c528,0x90000);
    for(unsigned n:{0,1,2,4,127,128,129,130,309}){put(root+4,n);check(0x1d7d50,0x77000,0,0);}
    printf("PASS packed record bytes through bounded native copy %u\n",bulkHits[3]);
    for(auto v:bulkHits)assert(v);
    printf("PASS copied %u bytes, filled %u bytes and indexed %u chunk headers through production prefixes\n",bulkHits[0],bulkHits[1],bulkHits[2]);
    for(auto n:heapHits)assert(n);
    printf("PASS native heap prefixes vacant/gap/ascending/descending %u/%u/%u/%u records\n",heapHits[0],heapHits[1],heapHits[2],heapHits[3]);
    assert(records>10000);
    printf("PASS %u generated-function differential calls, %u records batched; all GPRs, PC, delay state and full fixture RAM match\n",cases,records);
}
