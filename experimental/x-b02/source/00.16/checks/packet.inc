#include "../src/geometry_packet.h"
static void packetTests(){
    std::vector<uint64_t> q={1ull|(2ull<<60),0x5e,0,0x47,0,0}; // A+D TEST and XYZ
    auto valid=[&]{return xbOrdinaryPacket(reinterpret_cast<const uint8_t*>(q.data()),q.size()*8);};
    assert(valid());
    q[3]=0x61;assert(!valid()); // FINISH
    q[3]=0x54;assert(!valid()); // TRXDIR
    q[3]=0x4e;assert(valid());
    q.pop_back();assert(!valid());
    q={3ull|(1ull<<60)|(1ull<<58),5,0,0,0,0};assert(valid()); // odd REGLIST padded to 16
    q[1]=14;assert(!valid());
    q[0]|=2ull<<58;assert(!valid());
    q.resize(8200);assert(!valid());
    q={};assert(!valid());
    puts("PASS grouped GIF guard accepts complete ordinary PACKED/REGLIST, rejects transfer, FINISH, truncated, oversize and empty packets");
}
