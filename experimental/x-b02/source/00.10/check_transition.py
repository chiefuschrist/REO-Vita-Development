"""Run the File #2 card-to-boot branch from little-endian ELF words.
Synthetic RAM starts just after the icon load. External calls are explicit below.
The small instruction subset fails closed on any unrecognized operation.
"""
from retail_elf import read, loads, data

CARD, BOOT, END = 0x600000, 0x610000, 0x101
def signed(value, bits):
    return (value ^ (1 << (bits-1))) - (1 << (bits-1))

def check(status):
    mem = bytearray(32 * 1024 * 1024)
    for start,end,offset in loads:
        mem[start:end] = data[offset:offset+end-start]
    def get(a,n):
        assert 0 <= a <= len(mem)-n
        return int.from_bytes(mem[a:a+n], 'little')
    def put(a,n,v):
        assert 0 <= a <= len(mem)-n
        mem[a:a+n]=(v % (1<<(8*n))).to_bytes(n,'little')
    put(0x303680,4,CARD)
    put(CARD+1,1,1)
    put(BOOT+9,1,3)
    put(0x3032dc,4,0)
    clean=[];transitions=[];starts=[]
    def tick():
        r=[0]*32
        r[4]=BOOT; r[29]=0x700000; r[31]=END
        pc=0x1483c0; after=None
        for _ in range(500):
            if pc==END: return
            if pc in (0x14c340,0x14bee0,0x13b0f0,0x147ad0):
                if pc==0x14c340:
                    assert r[31]==0x14f644 and r[16]==CARD and r[6]==1
                    assert get(CARD+2,1)==1 and get(CARD+0x2c,4)==8
                    put(0x303234,4,status);r[2]=status;starts.append(pc)
                elif pc==0x14bee0: pass  # per-tick backend service, synthetic idle/pending
                elif pc==0x13b0f0: clean.append(r[4])
                elif pc==0x147ad0: transitions.append(r[4])
                pc=r[31]; continue
            ins=get(pc,4)
            op=ins>>26; s=ins>>21&31; t=ins>>16&31; d=ins>>11&31
            imm=signed(ins&65535,16)
            dest=None
            if ins==0: pass
            elif op==0:
                fn=ins&63
                if fn==8: dest=r[s]
                elif fn==0: r[d]=r[t]<<(ins>>6&31)
                elif fn==37: r[d]=r[s]|r[t]
                elif fn in (33,45): r[d]=r[s]+r[t]
                else: raise ValueError(hex(pc),hex(ins))
            elif op in (4,5):
                if (r[s]==r[t])==(op==4): dest=pc+4+imm*4
            elif op==3: r[31]=pc+8;dest=(ins&0x3ffffff)*4
            elif op==9: r[t]=signed((r[s]+imm)&0xffffffff,32)
            elif op==10: r[t]=int(r[s]<imm)
            elif op==11: r[t]=int((r[s]&0xffffffffffffffff)<(imm&0xffffffffffffffff))
            elif op==15: r[t]=signed((ins&65535)<<16,32)
            elif op in (32,35,36,37,55,30):
                n={32:1,35:4,36:1,37:2,55:8,30:16}[op]
                v=get(r[s]+imm,n);r[t]=signed(v,n*8) if op in (32,35,55,30) else v
            elif op in (40,41,43,63,31):
                n={40:1,41:2,43:4,63:8,31:16}[op];put(r[s]+imm,n,r[t])
            else: raise ValueError(hex(pc),hex(ins))
            r[0]=0
            pc,after=(pc+4 if after is None else after),dest
        raise AssertionError("tick did not return")
    tick()
    assert get(BOOT+9,1)==3
    assert starts==[0x14c340] and not clean
    if status==-254:
        assert (get(CARD+2,1),get(CARD+0x2c,4),get(CARD+0x10,4))==(4,0,1)
        tick()
        assert clean==[0x152970,0x152de0] and transitions==[7]
        assert get(BOOT+9,1)==4 and get(BOOT+10,1)==20
        print('terminal -254: message 8 -> 0, phase 1 -> 4, timer 1 -> 0; callbacks removed; stage 3 -> 4 with countdown 20')
    else:
        tick()
        assert get(CARD+2,1)==1 and get(CARD+0x2c,4)==8 and get(BOOT+9,1)==3
        assert not clean and not transitions
        print('pending -1: two ticks retained stage 3 / phase 1 / message 8; callbacks retained')
    assert starts==[0x14c340]
if __name__=='__main__':
    assert read(0x259bd0,12)==b'MCICON2.BIN\0'
    for address,word in [(0x254f08,0x1484c0),(0x254f0c,0x1484ec),(0x259c04,0x14f388),
                         (0x259c50,0x14fa00),(0x2187ec,0x14c400)]:
        assert int.from_bytes(read(address,4),'little')==word
    check(-254)
    check(-1)
