#pragma once
// A guest that waits by polling -- NtYieldExecution in a loop, or a zero
// KeDelayExecutionThread -- turns sched_yield into a busy loop. The title gets
// three cores here and the runtime's GPU ring consumer needs one of them, so a
// guest thread spinning in yields takes a core from the main thread or the
// renderer (the profiles of a match showed three worker threads at about half a
// core each, most of it in yields).
//
// The first few yields of a burst stay plain yields, so a wait that ends at
// once costs nothing extra. A thread that keeps coming back within half a
// millisecond is spinning, and gets a sleep that grows by 10 us a yield up to a
// cap of 100 us. pes2017_yield_sleep_us in config.ini sets the cap (0: plain
// yields always).
#include "../env.h"
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <ctime>
#include <sched.h>

namespace kernel
{
    inline void YieldBackoff()
    {
        using Clock = std::chrono::steady_clock;
        thread_local uint32_t spins = 0;
        thread_local Clock::time_point last{};
        static const uint32_t maxSleepUs = uint32_t(env::Number("PES17_YIELD_SLEEP_US", 100));
        static const uint32_t freeYields = uint32_t(env::Number("PES17_YIELD_SPINS", 32));

        if (maxSleepUs == 0) { sched_yield(); return; }
        const auto now = Clock::now();
        // Anything but a tight loop in between: it was not a spin.
        if (now - last > std::chrono::microseconds(500)) spins = 0;
        else if (spins < 0xFFFFFFF0u) ++spins;

        if (spins < freeYields)
        {
            sched_yield();
        }
        else
        {
            const uint32_t us = std::min(maxSleepUs, 10u * (spins - freeYields + 1));
            timespec wait{ 0, long(us) * 1000L };
            nanosleep(&wait, nullptr);
        }
        last = Clock::now();
    }
}
