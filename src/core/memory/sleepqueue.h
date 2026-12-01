// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include "common/types.h"
#include "core/memory/errno.h"
#include "core/memory/thr.h"
#include "core/memory/queue.h"

namespace Core {

struct Mtx;

// Matches FreeBSD <sys/sleepqueue.h> / kernel.c subr_sleepqueue.c constants
constexpr u32 SleepqType = 0x0ff;
constexpr u32 SleepqSleep = 0x000;
constexpr u32 SleepqCondvar = 0x001;
constexpr u32 SleepqPause = 0x002;
constexpr u32 SleepqSx = 0x003;
constexpr u32 SleepqLk = 0x004;
constexpr u32 SleepqInterruptible = 0x100;
constexpr u32 SleepqStopOnBdry = 0x200;

constexpr u32 SleepqNumQueues = 2;

// Matches FreeBSD struct sleepqueue (kernel.c subr_sleepqueue.c).
struct SleepQueue : ListEntry<SleepQueue> {
    Tailq<KThread> sq_blocked[SleepqNumQueues];
    u32 sq_blockedcnt[SleepqNumQueues]{};
    List<SleepQueue> sq_free;
    const void* sq_wchan{};
    u32 sq_type{};
};

// Matches kernel.c sleepq_* (subr_sleepqueue.c)
SleepQueue* SleepqAlloc();
void SleepqFree(SleepQueue* sq);
void SleepqLock(const void* wchan);
SleepQueue* SleepqLookup(const void* wchan);
void SleepqRelease(const void* wchan);
void SleepqAdd(const void* wchan, Mtx* lock, const char* wmesg, u32 flags, s32 queue);
void SleepqSetTimeout(const void* wchan, s32 timo);
void SleepqSetTimeoutNs(const void* wchan, u64 timeout_ns);
void SleepqWait(const void* wchan, s32 pri);
KernelError SleepqWaitSig(const void* wchan, s32 pri);
KernelError SleepqTimedwait(const void* wchan, s32 pri);
KernelError SleepqTimedwaitSig(const void* wchan, s32 pri);
s32 SleepqSignal(const void* wchan, u32 flags, s32 pri, s32 queue);
// Sony extension (kernel.c:731736): wake a specific thread sleeping on wchan.
s32 SleepqSignalTo(const void* wchan, u32 flags, s32 pri, s32 queue, KThread* std);
s32 SleepqBroadcast(const void* wchan, u32 flags, s32 pri, s32 queue);
void SleepqRemove(KThread* td, const void* wchan);
s32 SleepqAbort(KThread* td, KernelError intrval);

} // namespace Core
