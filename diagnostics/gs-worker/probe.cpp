// Include the pinned translation unit so the harness can inspect its private queue under its mutex.
#include "ps2_gs_gpu.cpp"
#include <array>
#ifdef __vita__
#include <psp2/io/stat.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/threadmgr.h>
#endif

// Contract from resident_geometry/upstream/context_layout.hpp.
static_assert(alignof(R5900Context) == 16 && sizeof(R5900Context) == 1648);
static_assert(offsetof(R5900Context, r) == 0 && offsetof(R5900Context, pc) == 512);
static_assert(offsetof(R5900Context, vu0_vf) == 576 && offsetof(R5900Context, vi) == 1088);
static_assert(offsetof(R5900Context, vu0_q) == 1120 && offsetof(R5900Context, vu0_acc) == 1152);
static_assert(offsetof(R5900Context, in_delay_slot) == 1372 && offsetof(R5900Context, branch_pc) == 1376);
static_assert(offsetof(R5900Context, f) == 1508 && offsetof(R5900Context, fcr31) == 1636);

namespace {
FILE* report = stdout;
unsigned checks = 0, failures = 0;
void note(const char* text) {
    std::fprintf(report, "%s\n", text);
    std::fflush(report);
}
void check(bool ok, const char* name) {
    ++checks;
    if (!ok) ++failures;
    std::fprintf(report, "%s %s\n", ok ? "PASS" : "FAIL", name);
    std::fflush(report);
}

#ifdef __vita__
int guard(SceSize, void*) {
    sceKernelDelayThread(30000000);
    note("FAIL watchdog 30s");
    sceKernelExitProcess(2);
    return 0;
}
#endif

bool cleanSession() {
    std::lock_guard lock(g_gsAsync.m);
    return !g_gsAsync.started && !g_gsAsync.worker.joinable() && !g_gsAsync.stopping &&
           !g_gsAsync.busy && g_gsAsync.queue.empty() && !g_gsAsync.queuedBytes &&
           !g_gsAsync.enqueued && !g_gsAsync.completed && !g_gsAsync.handed;
}

// Park an actual queued control without depending on process environment support.
// The watchdog covers all waits; the worker is joined before these flags expire.
struct ParkedControl {
    std::mutex mutex;
    std::condition_variable changed;
    bool entered = false, released = false;
    void submit() {
        gsSubmitBackendControl([this] {
            std::unique_lock lock(mutex);
            entered = true;
            changed.notify_one();
            changed.wait(lock, [&] { return released; });
        });
        std::unique_lock lock(mutex);
        changed.wait(lock, [&] { return entered; });
    }
    void release() {
        std::lock_guard lock(mutex);
        released = true;
        changed.notify_one();
    }
};

void run() {
    std::vector<uint8_t> vram(4u * 1024 * 1024);
    GS gs;
    gs.init(vram.data(), vram.size());
    check(cleanSession(), "new software session has no worker or debt");

    // Synthetic GIFtag: one packed A+D triple (tag, register data, register address).
    ParkedControl first;
    first.submit();
    std::array<uint64_t, 4> packet{(1ull << 60) | 0x8001u, 0xEu, 17u, GS_REG_FRAME_1};
    gs.processGIFPacket(reinterpret_cast<const uint8_t*>(packet.data()), sizeof(packet));
    packet[2] = 99;
    std::array<unsigned, 2> observed{};
    const auto producer = std::this_thread::get_id();
    bool separate = false;
    gsSubmitBackendControl([&] {
        separate = t_isGsWorker && std::this_thread::get_id() != producer;
        observed[0] = gs.getContextFrame(0).fbp;
    });
    gs.writeRegister(GS_REG_FRAME_1, 29);
    gsSubmitBackendControl([&] { observed[1] = gs.getContextFrame(0).fbp; });
    {
        std::lock_guard lock(g_gsAsync.m);
        check(g_gsAsync.started && g_gsAsync.busy && g_gsAsync.handed == 1 &&
              g_gsAsync.completed == 0 && g_gsAsync.enqueued == 5 &&
              g_gsAsync.queue.size() == 4, "in-flight work does not retire queued items");
    }
    first.release();
    gsDrain();
    check(separate, "runtime callback executed on the GS worker");
    check(observed[0] == 17 && observed[1] == 29, "owned GIF bytes and register writes retire FIFO");
    {
        std::lock_guard lock(g_gsAsync.m);
        check(g_gsAsync.completed == 5 && g_gsAsync.handed == 5 && !g_gsAsync.queuedBytes &&
              !g_gsAsync.busy && g_gsAsync.queue.empty(), "drain retires five items and releases bytes");
    }

    note("BEGIN cancellation");
    ParkedControl blocked;
    blocked.submit();
    std::atomic<bool> ran{false};
    std::mutex waitMutex;
    std::condition_variable state;
    bool entering = false, returned = false;
    auto canceled = gsSubmitBackendControl([&] { ran = true; });
    std::thread waiter([&] {
        {
            std::lock_guard lock(waitMutex);
            entering = true;
            state.notify_one();
        }
        gsDrain();
        std::lock_guard lock(waitMutex);
        returned = true;
        state.notify_one();
    });
    {
        std::unique_lock lock(waitMutex);
        state.wait(lock, [&] { return entering; });
        check(!state.wait_for(lock, std::chrono::milliseconds(30), [&] { return returned; }),
              "drainer stays pending while its target is parked");
    }
    ps2GsRequestWorkerStop();
    waiter.join();
    check(!ran && !canceled->done.load(), "stop releases drainer with queued callback canceled");
    blocked.release();
    ps2GsJoinWorker();
    {
        std::lock_guard lock(g_gsAsync.m);
        check(!ran && !g_gsAsync.started && !g_gsAsync.worker.joinable() && !g_gsAsync.busy &&
              !g_gsAsync.queuedBytes && g_gsAsync.queue.empty(), "join settled the canceled session");
    }
    gs.init(vram.data(), vram.size());
    check(cleanSession(), "reinitialization cleared serials and stop state");
    gs.writeRegister(GS_REG_FRAME_1, 41);
    gsDrain();
    check(gs.getContextFrame(0).fbp == 41 && !ran, "fresh worker executed only new session work");
    ps2GsJoinWorker();
}
}

int main() {
#ifdef __vita__
    sceIoMkdir("ux0:data/REOutbreak", 0777);
    sceIoMkdir("ux0:data/REOutbreak/logs", 0777);
    report = std::fopen("ux0:data/REOutbreak/logs/gs-worker.txt", "w");
    if (!report) return 2;
    note("REO GS Worker 00.11 native Vita");
    const auto id = sceKernelCreateThread("reo_gs_guard", guard, 0x60, 65536, 0, 0, nullptr);
    if (id < 0 || sceKernelStartThread(id, 0, nullptr) < 0) { note("FAIL starting watchdog"); return 2; }
#else
    note("REO GS Worker 00.11 host");
#endif
    note("BEGIN runtime software GS session");
    run();
    std::fprintf(report, "RESULT %u/%u passed\n", checks - failures, checks);
    std::fflush(report);
    return failures ? 1 : 0;
}
