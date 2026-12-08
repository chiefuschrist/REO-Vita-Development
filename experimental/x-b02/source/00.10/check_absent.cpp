// Host check of the same recovered card service that is linked on Vita.
#include "runtime/memory_card/card_rpc.h"
#include <cassert>
#include <iostream>
int main() {
    using Service=reo::memory_card::Service;
    Service card(std::array<Service::Path,2>{});
    std::vector<uint8_t> packet(1044);
    unsigned replies=0;
    auto write=[&](uint32_t,const void* data,size_t size) {
        assert(size==192);
        auto bytes=static_cast<const uint8_t*>(data);
        for(size_t i=0;i<size;++i) assert(bytes[i]==0);
        ++replies;
        return true;
    };
    auto read=[](uint32_t,void*,size_t){return false;};
    for (uint8_t port : {0,1}) {
        for (int cmd : {1,2,12,13,15,16,17}) {
            bool named=cmd==2 || cmd==12 || cmd==13 || cmd==15;
            packet.assign(1044,0);
            packet[named?0:4]=port;
            assert(card.call(cmd,packet,read,write)==-1);
        }
        assert(card.rename(port,"from","to")==-1);
    }
    assert(replies==2 && card.call(6,packet,read,write)==-5);
    assert(std::filesystem::is_empty(std::filesystem::current_path()));
    std::cout << "Both absent ports returned -1 for info, open, chdir, delete, directory, format, unformat and rename. Both info responses zero-filled. Invalid handle write rejected. Scratch directory remained empty.\n";
}
