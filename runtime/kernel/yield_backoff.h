#pragma once
// A guest that waits by polling -- NtYieldExecution in a loop, or a zero
// KeDelayExecutionThread -- yields the core and tries again. The earlier version
// of this file slept in the loop after a burst of yields and followed the phone's
// thermal status; that was written for the Android port and is gone here (the old
// text is in the branch backup-sebelum-hapus-hp-2026-12-07).
#include <sched.h>

namespace kernel
{
    inline void YieldBackoff() { sched_yield(); }
}
