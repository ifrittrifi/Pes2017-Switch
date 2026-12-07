#pragma once
// D3D's fence poll (pes_hooks.cpp) used to give the core away with a 100 us sleep every time the
// answer was "not yet". On the console a sleep that short wakes late (about a millisecond), and
// the title waits on a fence five times a frame: the wait was longer than the GPU's own work.
//
// Here the waiter sleeps on an address instead, and the command processor wakes it the moment it
// writes a fence word (Signal, called right after those writes). A timeout stays as the net for
// any fence the processor writes some other way.
#include <atomic>
#include <chrono>
#include <cstdint>
#include <thread>
#ifdef __SWITCH__
#include <switch.h>
#endif

namespace fence_wait
{
    inline std::atomic<uint32_t>& Epoch()
    {
        alignas(4) static std::atomic<uint32_t> epoch{ 0 };
        return epoch;
    }

    inline std::atomic<uint32_t>& Waiters()
    {
        static std::atomic<uint32_t> waiters{ 0 };
        return waiters;
    }

    // After the command processor wrote a fence word.
    inline void Signal()
    {
        Epoch().fetch_add(1, std::memory_order_seq_cst);
#ifdef __SWITCH__
        if (Waiters().load(std::memory_order_seq_cst))
            svcSignalToAddress(reinterpret_cast<void*>(&Epoch()), SignalType_Signal, 0, -1);
#endif
    }

    // What the waiter reads before it asks the question; Wait takes it back.
    inline uint32_t Seen() { return Epoch().load(std::memory_order_seq_cst); }

    // Sleep until the next Signal, or the timeout. Returns at once if one came since Seen.
    inline void Wait(uint32_t seen, uint32_t timeoutUs)
    {
#ifdef __SWITCH__
        Waiters().fetch_add(1, std::memory_order_seq_cst);
        if (Epoch().load(std::memory_order_seq_cst) == seen)
            svcWaitForAddress(reinterpret_cast<void*>(&Epoch()), ArbitrationType_WaitIfEqual,
                              s32(seen), s64(timeoutUs) * 1000);
        Waiters().fetch_sub(1, std::memory_order_seq_cst);
#else
        (void)seen;
        std::this_thread::sleep_for(std::chrono::microseconds(timeoutUs));
#endif
    }
}
