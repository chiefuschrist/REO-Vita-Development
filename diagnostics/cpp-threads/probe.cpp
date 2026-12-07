#include <array>
#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <exception>
#include <mutex>
#include <thread>

#ifdef __vita__
#include <psp2/io/stat.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/threadmgr.h>
#endif

namespace {
using namespace std::chrono_literals;
FILE* output = stdout;
unsigned passed = 0;
unsigned failed = 0;

void line(const char* message) {
    std::fprintf(output, "%s\n", message);
    std::fflush(output);
}

void check(bool ok, const char* name) {
    if (ok) ++passed;
    else ++failed;
    std::fprintf(output, "%s %s\n", ok ? "PASS" : "FAIL", name);
    std::fflush(output);
}

#ifdef __vita__
int watchdog(SceSize, void*) {
    sceKernelDelayThread(30000000);
    line("FAIL watchdog expired after 30 seconds");
    sceKernelExitProcess(2);
    return 0;
}
#endif

long long microseconds() {
#ifdef __vita__
    return sceKernelGetSystemTimeWide();
#else
    return std::chrono::duration_cast<std::chrono::microseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count();
#endif
}

void test_timeout() {
    std::mutex mutex;
    std::condition_variable cv;
    std::unique_lock lock(mutex);
    const auto start = microseconds();
    const bool ready = cv.wait_for(lock, 20ms, [] { return false; });
    const auto elapsed = microseconds() - start;
    std::fprintf(output, "TIMEOUT elapsed_us=%lld\n", elapsed);
    check(!ready && lock.owns_lock() && elapsed >= 20000,
          "false predicate timed out and mutex reacquired");
}

void test_workers() {
    constexpr unsigned rounds = 32;
    std::mutex mutex;
    std::condition_variable work, progress;
    unsigned started = 0, generation = 0, completed = 0;
    bool stop = false;
    std::array<unsigned, 2> sums{};
    std::array<std::thread, 2> workers;
    for (unsigned i = 0; i < workers.size(); ++i) {
        workers[i] = std::thread([&, i] {
            unsigned seen = 0;
            std::unique_lock lock(mutex);
            ++started;
            progress.notify_one();
            for (;;) {
                work.wait(lock, [&] { return stop || generation != seen; });
                if (stop) break;
                seen = generation;
                sums[i] += seen;
                ++completed;
                progress.notify_one();
            }
        });
    }
    std::unique_lock lock(mutex);
    progress.wait(lock, [&] { return started == workers.size(); });
    check(workers[0].joinable() && workers[1].joinable() &&
          workers[0].get_id() != workers[1].get_id(), "two distinct live C++ workers");
    for (generation = 1; generation <= rounds; ++generation) {
        completed = 0;
        work.notify_all();
        progress.wait(lock, [&] { return completed == workers.size(); });
    }
    check(sums[0] == 528 && sums[1] == 528, "both workers completed every generation");
    stop = true;
    work.notify_all();
    lock.unlock();
    for (auto& worker : workers) worker.join();
    check(!workers[0].joinable() && !workers[1].joinable(), "shutdown and join");
}
}

int main() {
#ifdef __vita__
    sceIoMkdir("ux0:data/REOutbreak", 0777);
    sceIoMkdir("ux0:data/REOutbreak/logs", 0777);
    output = std::fopen("ux0:data/REOutbreak/logs/cpp-threads.txt", "w");
    if (!output) return 2;
    line("REO C++ threads 00.09 native Vita");
    const auto id = sceKernelCreateThread("reo_cpp_guard", watchdog, 0x60, 0x10000, 0, 0, nullptr);
    if (id < 0 || sceKernelStartThread(id, 0, nullptr) < 0) {
        line("FAIL watchdog startup");
        return 2;
    }
#else
    line("REO C++ threads 00.09 host");
#endif
    std::set_terminate([] { line("FAIL unexpected C++ termination"); std::abort(); });
    line("BEGIN workers");
    test_workers();
    line("BEGIN timed wait");
    test_timeout();
    std::fprintf(output, "RESULT %u/%u passed\n", passed, passed + failed);
    std::fflush(output);
    return failed ? 1 : 0;
}
