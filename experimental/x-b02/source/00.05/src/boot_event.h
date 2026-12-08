#pragma once
#include "retail_boot_trace.h"
#include <atomic>
#include <cstdio>
// Each call site has an independent budget across all workers.
#define BOOT_EVENT(limit, ...) do { static std::atomic<unsigned> emitted{0}; \
    if (emitted.load(std::memory_order_relaxed) < (limit) && emitted.fetch_add(1,std::memory_order_relaxed) < (limit)) { \
        char message[192]; std::snprintf(message,sizeof(message),__VA_ARGS__); reoRetailMark(message); } } while (0)
