#include "oracle.hpp"
#include "storage.hpp"
#include <chrono>
#include <future>
#include <thread>
struct Host {
    bool before(Step step,const Policy& p) {
        if(step.op!=Op::external)return true;
        if(p.slots[0].state!=State::sleeping || !p.slots[0].suspended)return false;
        std::promise<unsigned> done;
        auto result=done.get_future();
        std::thread producer([&]{done.set_value(1);});
        bool ready=result.wait_for(std::chrono::seconds(2))==std::future_status::ready;
        producer.join();
        return ready && result.get()==1;
    }
    bool after(Step,const Policy&){return true;}
};
int main() {
    struct Slot {bool live=false; int* alloc=nullptr;} slots[2];
    int bytes[2]{},releases=0,allocations=0;
    auto release=[&](int* p){if(p==&bytes[0])++releases;};
    for(int fail=0;fail<=1;++fail){
        if(reservePair(slots,[&](int n){++allocations;return n==fail?nullptr:&bytes[n];},release)
           || slots[0].alloc || slots[1].alloc || releases!=fail)return 5;
    }
    slots[1].live=true;
    if(reservePair(slots,[&](int n){++allocations;return &bytes[n];},release) || allocations!=3)return 6;
    Host backend;
    unsigned count=0;
    if(!exercise(backend,count))return 1;
    Policy p;
    if(p.apply(Op::wake,2) || p.apply(Op::retire,0) || p.apply(Op::sleep,0) ||
       !p.apply(Op::start,0) || p.apply(Op::start,0) || p.apply(Op::retire,0) ||
       p.apply(Op::sleep,0) || p.apply(Op::release,0))return 2;
    p.slots[0].tokens=UINT32_MAX;
    if(p.apply(Op::wake,0) || p.slots[0].tokens!=UINT32_MAX ||
       !p.apply(Op::cancel,0) || p.apply(Op::wake,0) || p.apply(Op::cancel,0))return 3;
    struct Fail : Host { bool before(Step s,const Policy& p) {
        return s.op!=Op::external && Host::before(s,p);
    }};
    Fail failure;
    unsigned partial=0;
    if(exercise(failure,partial) || partial!=8)return 4;
    std::printf("PASS %u literal checkpoints; independent external producer; illegal lifecycle, token overflow, terminal resume and injected external failure at step %u; both allocation failures and live-slot protection\n",count,partial);
}
