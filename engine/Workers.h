// A small pool that renders voices in parallel with the audio thread.
// The audio thread takes jobs too, so a worker that wakes late costs nothing: its work is
// already done. It only ever waits for voices that a worker has actually started.
#pragma once
#include <atomic>
#include <condition_variable>
#include <mutex>
#include <thread>
#include <vector>
#include "Simd.h"
#ifdef __APPLE__
#include <pthread.h>
#include <pthread/qos.h>
#endif
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace engine {

class Workers {
public:
    static constexpr int kMax = 3; // helpers; more adds overhead faster than speed
    using Job = void (*)(void* ctx, int index, int lane);

    ~Workers() { stop(); }
    int lanes() const { return helpers.load(std::memory_order_acquire) + 1; }

    // Not for the audio thread. Safe to call again.
    void start() {
        if (!threads.empty()) return;
        const int n = std::min(kMax, std::max(0, (int)std::thread::hardware_concurrency() - 1));
        quit = false;
        for (int i = 0; i < n; ++i) threads.emplace_back([this, i] { loop(i + 1); });
        helpers.store(n, std::memory_order_release);
    }
    void stop() {
        if (threads.empty()) return;
        helpers.store(0, std::memory_order_release);
        { std::lock_guard<std::mutex> g(m); quit = true; }
        cv.notify_all();
        for (auto& t : threads) t.join();
        threads.clear();
    }

    void run(Job j, void* c, int count) {
        {   // publish; generation makes stale wake-ups harmless
            std::lock_guard<std::mutex> g(m);
            job = j; ctx = c; total = count; done.store(0, std::memory_order_relaxed);
            next.store((uint64_t)++generation << 32, std::memory_order_release);
        }
        cv.notify_all();
        take(j, c, count, generation, 0);
        for (int spin = 0; done.load(std::memory_order_acquire) < count; ++spin) { if (spin < 2000) cpuRelax(); else std::this_thread::yield(); }
    }

private:
    void take(Job j, void* c, int count, uint32_t gen, int lane) {
        uint64_t s = next.load(std::memory_order_acquire);
        while ((uint32_t)(s >> 32) == gen && (int)(uint32_t)s < count) {
            if (!next.compare_exchange_weak(s, s + 1, std::memory_order_acq_rel)) continue;
            j(c, (int)(uint32_t)s, lane);
            done.fetch_add(1, std::memory_order_release);
            s = next.load(std::memory_order_acquire);
        }
    }
    void loop(int lane) {
#ifdef _WIN32
        SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_TIME_CRITICAL);
#endif
#ifdef __APPLE__
        pthread_set_qos_class_self_np(QOS_CLASS_USER_INTERACTIVE, 0); // performance cores, not efficiency cores
#endif
        const FlushDenormals guard;
        uint32_t seen = 0;
        for (;;) {
            Job j; void* c; int count;
            {
                std::unique_lock<std::mutex> g(m);
                cv.wait(g, [&] { return quit || generation != seen; });
                if (quit) return;
                seen = generation; j = job; c = ctx; count = total;
            }
            take(j, c, count, seen, lane);
        }
    }
    std::vector<std::thread> threads; std::atomic<int> helpers{0}; // how many of them the audio thread may count on
    std::mutex m; std::condition_variable cv;
    bool quit = false; uint32_t generation = 0;
    Job job = nullptr; void* ctx = nullptr; int total = 0;
    std::atomic<uint64_t> next{0}; std::atomic<int> done{0};
};

} // namespace engine
