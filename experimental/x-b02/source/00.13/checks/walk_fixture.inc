
int main(){
    PS2Runtime ref,fast;setup(ref);setup(fast);xbInstallWalks(fast);
    const unsigned root=0x1000;
    std::vector<uint8_t> image(1<<20,0);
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
        for(int j:{0,1,17,77}){check(0x1d5f70,n,j,0);check(0x1d60e0,n,j,2);}
    }
    assert(records>10000);
    printf("PASS %u generated-function differential calls, %u records batched; all GPRs, PC, delay state and full fixture RAM match\n",cases,records);
}
