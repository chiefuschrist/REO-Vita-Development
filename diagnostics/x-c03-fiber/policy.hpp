#pragma once
#include <array>
#include <cstdint>

enum class State { idle, ready, running, sleeping, terminal };
enum class Op { start, pick, wake, external, sleep, suspend, release, priority, cancel, retire };
struct Slot {
    State state = State::idle;
    unsigned priority = 0, tokens = 0;
    bool suspended = false;
};
struct Policy {
    std::array<Slot,2> slots{};
    int owner = -1;
    bool apply(Op op, unsigned id, unsigned arg = 0) {
        if (id >= slots.size()) return false;
        Slot& s = slots[id];
        if (op == Op::pick) {
            int next = owner;
            for (int i = 0; i < 2; ++i) {
                const auto& slot = slots[i];
                if (slot.state == State::ready && !slot.suspended &&
                    (next < 0 || slot.priority < slots[next].priority)) next = i;
            }
            if (owner != next && owner >= 0) slots[owner].state = State::ready;
            owner = next;
            if (next >= 0) slots[next].state = State::running;
            return true;
        }
        if (op == Op::start) {
            if (s.state != State::idle) return false;
            s = {State::ready,arg,0,false};
            return true;
        }
        if (op == Op::retire) {
            if (s.state != State::terminal) return false;
            s = {};
            return true;
        }
        if (s.state == State::idle || s.state == State::terminal) return false;
        switch (op) {
        case Op::wake: case Op::external:
            if (s.state == State::sleeping) s.state = State::ready;
            else if (s.tokens == UINT32_MAX) return false;
            else ++s.tokens;
            return true;
        case Op::sleep:
            if (int(id) != owner) return false;
            if (s.tokens) --s.tokens;
            else {s.state = State::sleeping; owner = -1;}
            return true;
        case Op::suspend:
            if (s.suspended) return false;
            s.suspended = true;
            if (owner == int(id)) {s.state = State::ready; owner = -1;}
            return true;
        case Op::release:
            if (!s.suspended) return false;
            s.suspended = false;
            return true;
        case Op::priority: s.priority = arg; return true;
        case Op::cancel:
            if (owner == int(id)) owner = -1;
            s = {State::terminal,s.priority,0,false};
            return true;
        default: return false;
        }
    }
};
