#pragma once
// Both slots must be retired before reserving a pair. No SceFiber is initialized
// until both allocations succeed. Frees only allocations made in this call.
template<class Slot,class Allocate,class Release>
bool reservePair(Slot (&slots)[2],Allocate allocate,Release release){
    for(const auto& slot:slots)if(slot.live || slot.alloc)return false;
    slots[0].alloc=allocate(0);
    if(!slots[0].alloc)return false;
    slots[1].alloc=allocate(1);
    if(slots[1].alloc)return true;
    release(slots[0].alloc);
    slots[0].alloc=nullptr;
    return false;
}
