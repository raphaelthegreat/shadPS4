// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include <algorithm>
#include <bit>
#include <chrono>
#include <cstring>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

#include "common/logging/log.h"
#include "common/rdtsc.h"
#include "common/singleton.h"
#include "core/file_sys/fs.h"
#include "core/memory/callout.h"
#include "core/memory/hrtimer.h"
#include "core/memory/event.h"
#include "core/memory/mutex.h"
#include "core/memory/sleepqueue.h"
#include "core/platform.h"

namespace Core {

namespace {

u64 MonotonicNowNs() {
    const auto now = std::chrono::steady_clock::now().time_since_epoch();
    return static_cast<u64>(std::chrono::duration_cast<std::chrono::nanoseconds>(now).count());
}

void WakeupWchan(const void* wchan) {
    SleepqLock(wchan);
    SleepqBroadcast(wchan, SleepqSleep, 0, 0);
    SleepqRelease(wchan);
}

// Filter numbers matching kernel.c sysfilt_ops (filter + 23 < 24 -> -1..-23)
constexpr s16 EvfiltRead = -1;
constexpr s16 EvfiltWrite = -2;
constexpr s16 EvfiltAio = -3;
constexpr s16 EvfiltVnode = -4;
constexpr s16 EvfiltProc = -5;
constexpr s16 EvfiltSignal = -6;
constexpr s16 EvfiltTimer = -7;
constexpr s16 EvfiltFs = -9;
constexpr s16 EvfiltLio = -10;
constexpr s16 EvfiltUser = -11;
constexpr s16 EvfiltPolling = -12;
constexpr s16 EvfiltDisplay = -13;
constexpr s16 EvfiltGraphicsCore = -14;
constexpr s16 EvfiltHrTimer = -15;

// kevent flags (matching kernel.c)
constexpr u16 EvAdd = 0x0001u;
constexpr u16 EvDelete = 0x0002u;
constexpr u16 EvEnable = 0x0004u;
constexpr u16 EvDisable = 0x0008u;
constexpr u16 EvOneShot = 0x0010u;
constexpr u16 EvClear = 0x0020u;
constexpr u16 EvReceipt = 0x0040u;
constexpr u16 EvDispatch = 0x0080u;
constexpr u16 EvSysFlags = 0xf000u;
constexpr u16 EvError = 0x4000u;
constexpr u16 EvEof = 0x8000u;

// EVFILT_USER fflags (matching kernel.c filt_usertouch)
constexpr u32 NoteTrigger = 0x01000000u;
constexpr u32 NoteFfCtrlMask = 0xc0000000u;
constexpr u32 NoteFfLagsMask = 0x00ffffffu;
constexpr u32 NoteFfAnd = 0x40000000u;
constexpr u32 NoteFfOr = 0x80000000u;
constexpr u32 NoteFfCopy = 0xc0000000u;

// knote kn_status bits (matching kernel.c)
constexpr u32 KnActive = 0x01u;
constexpr u32 KnQueued = 0x02u;
constexpr u32 KnDisabled = 0x04u;
constexpr u32 KnDetached = 0x08u;
constexpr u32 KnInflux = 0x10u;
constexpr u32 KnMarker = 0x20u;

// kqueue kq_state bits (matching kernel.c)
constexpr u32 KqSleep = 0x02u;
constexpr u32 KqFluxWait = 0x04u;
constexpr u32 KqClosing = 0x10u;
constexpr u32 KqEx = 0x20000u;

struct VideoOutEventHint {
    u64 event_id : 8;
    u64 video_id : 8;
    u64 flip_arg : 48;
};

struct VideoOutEventData {
    u64 time : 12;
    u64 count : 4;
    u64 flip_arg : 48;
};

struct KNoteKey {
    u64 ident{};
    s16 filter{};

    bool operator==(const KNoteKey& o) const = default;
};

struct KNoteKeyHash {
    size_t operator()(const KNoteKey& k) const noexcept {
        return std::hash<u64>{}(k.ident) ^ (static_cast<size_t>(static_cast<u16>(k.filter)) << 16);
    }
};

struct KQueue;

// Matches kernel.c struct knote
struct KNote {
    Kevent kn_kevent{};
    u32 kn_status{KnDetached};
    u32 kn_sfflags{};
    s64 kn_sdata{};
    s32 kn_hookid{};
    KQueue* kn_kq{nullptr};
    KNote* kn_tqe_prev{nullptr};
    KNote* kn_tqe_next{nullptr};
    void* kn_hook{nullptr};
};

// Matches kernel.c struct kqueue
struct KQueue {
    Mtx kq_lock{};
    s32 kq_refcnt{0};
    s32 kq_fd{-1};
    u32 kq_state{0};
    s32 kq_count{0};
    std::string kq_name;

    // Intrusive FIFO active queue (matching kq_head in kernel.c)
    KNote* kq_head{nullptr};
    KNote* kq_tail{nullptr};

    // Registered knotes keyed by (ident, filter)
    std::unordered_map<KNoteKey, std::unique_ptr<KNote>, KNoteKeyHash> kq_knotes;

    KQueue() {
        MtxInit(&kq_lock, "kqueue", nullptr, MtxDef);
    }

    ~KQueue() {
        MtxDestroy(&kq_lock);
    }
};

struct GlobalKqueueTable {
    Mtx mtx{};
    std::unordered_map<s32, KQueue*> kqueues;

    GlobalKqueueTable() {
        MtxInit(&mtx, "kqueue table", nullptr, MtxDef);
    }
};

GlobalKqueueTable g_kqueue_table;

// Matches kernel.c kqueue_acquire (0xffffffff82244680 / kern_event.c:0x641)
KQueue* KqueueAcquire(s32 fd) {
    MtxLock(&g_kqueue_table.mtx);
    const auto it = g_kqueue_table.kqueues.find(fd);
    if (it == g_kqueue_table.kqueues.end()) {
        MtxUnlock(&g_kqueue_table.mtx);
        return nullptr;
    }
    KQueue* kq = it->second;
    MtxLock(&kq->kq_lock);
    MtxUnlock(&g_kqueue_table.mtx);

    if ((kq->kq_state & KqClosing) != 0) {
        MtxUnlock(&kq->kq_lock);
        return nullptr;
    }
    ++kq->kq_refcnt;
    MtxUnlock(&kq->kq_lock);
    return kq;
}

// Matches kernel.c kqueue_release (kern_event.c:0x652)
void KqueueRelease(KQueue* kq) {
    MtxLock(&kq->kq_lock);
    const s32 ref = --kq->kq_refcnt;
    MtxUnlock(&kq->kq_lock);
    if (ref == 1) {
        WakeupWchan(&kq->kq_refcnt);
    }
}

// Active queue helpers (caller holds kq.kq_lock)
void KqEnqueue(KQueue& kq, KNote* kn) {
    if ((kn->kn_status & KnQueued) != 0) {
        return;
    }
    kn->kn_tqe_prev = kq.kq_tail;
    kn->kn_tqe_next = nullptr;
    if (kq.kq_tail != nullptr) {
        kq.kq_tail->kn_tqe_next = kn;
    } else {
        kq.kq_head = kn;
    }
    kq.kq_tail = kn;
    kn->kn_status |= KnQueued;
    if ((kn->kn_status & KnMarker) == 0) {
        ++kq.kq_count;
    }
}

void KqDequeue(KQueue& kq, KNote* kn) {
    if ((kn->kn_status & KnQueued) == 0) {
        return;
    }
    if (kn->kn_tqe_prev != nullptr) {
        kn->kn_tqe_prev->kn_tqe_next = kn->kn_tqe_next;
    } else {
        kq.kq_head = kn->kn_tqe_next;
    }
    if (kn->kn_tqe_next != nullptr) {
        kn->kn_tqe_next->kn_tqe_prev = kn->kn_tqe_prev;
    } else {
        kq.kq_tail = kn->kn_tqe_prev;
    }
    kn->kn_tqe_prev = nullptr;
    kn->kn_tqe_next = nullptr;
    kn->kn_status &= ~KnQueued;
    if ((kn->kn_status & KnMarker) == 0) {
        --kq.kq_count;
    }
}

// Enqueues kn and returns true if caller must call WakeupWchan(&kq) after unlocking kq_lock.
// Matches kernel.c kqueue_wakeup (0xffffffff82243170).
bool KqueueWakeupLocked(KQueue& kq, KNote* kn) {
    KqEnqueue(kq, kn);
    if ((kq.kq_state & KqSleep) != 0) {
        kq.kq_state &= ~KqSleep;
        return true;
    }
    return false;
}

bool ActivateNoteLocked(KQueue& kq, KNote* kn) {
    const u32 prev = kn->kn_status;
    kn->kn_status = prev | KnActive;
    if ((prev & (KnQueued | KnDisabled)) == 0) {
        return KqueueWakeupLocked(kq, kn);
    }
    return false;
}

// Sleeps on &kq.kq_state until KqFluxWait is woken.
// Caller holds kq.kq_lock on entry and on return.
void KqSleepInflux(KQueue& kq) {
    MtxUnlock(&kq.kq_lock);
    SleepqLock(&kq.kq_state);
    MtxLock(&kq.kq_lock);
    kq.kq_state |= KqFluxWait;
    MtxUnlock(&kq.kq_lock);
    SleepqAdd(&kq.kq_state, &kq.kq_lock, "kqflxwt", SleepqSleep, 0);
    SleepqWait(&kq.kq_state, 0);
    MtxLock(&kq.kq_lock);
}

// Clears KqFluxWait if set; returns true if caller should WakeupWchan(&kq.kq_state) after unlock.
bool KqTakeFluxWakeupLocked(KQueue& kq) {
    if ((kq.kq_state & KqFluxWait) != 0) {
        kq.kq_state &= ~KqFluxWait;
        return true;
    }
    return false;
}

// Matches kernel.c filt_timerexpire (0xffffffff82247390)
void FiltTimerExpire(void* arg) {
    auto* kn = static_cast<KNote*>(arg);
    KQueue* kq = kn->kn_kq;
    if (kq == nullptr) {
        return;
    }

    MtxLock(&kq->kq_lock);
    kn->kn_kevent.data += 1;
    const bool wake = ActivateNoteLocked(*kq, kn);
    const bool rearm = ((kn->kn_kevent.flags & EvOneShot) == 0) &&
                       ((kq->kq_state & KqClosing) == 0) &&
                       ((kn->kn_status & KnDetached) == 0);
    // kernel.c:469405: recomputes tvtohz from kn->kn_sdata on each rearm
    const s64 ms = kn->kn_sdata > 0 ? kn->kn_sdata : 1;
    const u64 interval_ns = static_cast<u64>(ms) * 1000000ULL;
    MtxUnlock(&kq->kq_lock);

    if (wake) {
        WakeupWchan(kq);
    }

    if (rearm) {
        auto* cp = static_cast<Callout*>(kn->kn_hook);
        if (cp != nullptr) {
            CalloutResetNs(cp, interval_ns, FiltTimerExpire, kn);
        }
    }
}

// Matches kernel.c filt_hrtimerexpire (0xffffffff82247ad0)
void FiltHrTimerExpire(void* arg) {
    auto* kn = static_cast<KNote*>(arg);
    KQueue* kq = kn->kn_kq;
    if (kq == nullptr) {
        return;
    }

    auto* hr = static_cast<HrCallout*>(kn->kn_hook);
    MtxLock(&kq->kq_lock);
    const bool wake_detach = (hr != nullptr) && (HrtProcessed(hr) != 0);
    kn->kn_kevent.data += 1;
    const bool wake_kq = ActivateNoteLocked(*kq, kn);
    MtxUnlock(&kq->kq_lock);

    if (wake_detach) {
        WakeupWchan(kn);
    }
    if (wake_kq) {
        WakeupWchan(kq);
    }
}

// Matches kernel.c filt_userattach / filt_usertouch / filt_user
KernelError FiltUserAttach(KNote& kn) {
    kn.kn_hookid = static_cast<s32>((kn.kn_sfflags >> 24) & 1u);
    kn.kn_status &= ~KnDetached;
    return KernelError::Ok;
}

void FiltUserTouch(KNote& kn, Kevent& kev, s32 type) {
    if (type == 2) {
        kev = kn.kn_kevent;
        kev.fflags = kn.kn_sfflags;
        kev.data = kn.kn_sdata;
        if ((kn.kn_kevent.flags & EvClear) != 0) {
            kn.kn_hookid = 0;
            kn.kn_kevent.data = 0;
            kn.kn_kevent.fflags = 0;
        }
        return;
    }

    // type == 1 (register / modify)
    const u32 ff = kev.fflags;
    if ((ff & NoteTrigger) != 0) {
        kn.kn_hookid = 1;
    }
    const u32 ffval = ff & NoteFfLagsMask;
    kev.fflags = ffval;
    switch (ff & NoteFfCtrlMask) {
    case NoteFfAnd:
        kn.kn_sfflags &= ffval;
        break;
    case NoteFfOr:
        kn.kn_sfflags |= ffval;
        break;
    case NoteFfCopy:
        kn.kn_sfflags = ffval;
        break;
    default:
        break;
    }
    kn.kn_sdata = kev.data;
    if ((kev.flags & EvClear) != 0) {
        kn.kn_hookid = 0;
        kn.kn_kevent.data = 0;
        kn.kn_kevent.fflags = 0;
    }
}

// Matches kernel.c filt_timerattach (0xffffffff82247270; caller does NOT hold kq->kq_lock)
KernelError FiltTimerAttach(KNote& kn) {
    kn.kn_kevent.flags |= EvClear;
    kn.kn_status &= ~KnDetached;
    auto* calloutp = new Callout();
    CalloutInit(calloutp, true);
    kn.kn_hook = calloutp;
    // kernel.c: tvtohz() always returns >= 1 tick; avoid 0ms busy-loop on periodic timers
    const s64 ms = kn.kn_sdata > 0 ? kn.kn_sdata : 1;
    const u64 interval_ns = static_cast<u64>(ms) * 1000000ULL;
    kn.kn_kevent.data = 0;
    CalloutResetNs(calloutp, interval_ns, FiltTimerExpire, &kn);
    return KernelError::Ok;
}

// Matches kernel.c filt_timerdetach (0xffffffff82247340; caller does NOT hold kq->kq_lock)
void FiltTimerDetach(KNote& kn) {
    auto* calloutp = static_cast<Callout*>(kn.kn_hook);
    if (calloutp != nullptr) {
        CalloutDrain(calloutp);
        delete calloutp;
        kn.kn_hook = nullptr;
    }
    kn.kn_status |= KnDetached;
}

// Matches kernel.c filt_hrtimerattach (0xffffffff822479c0; caller does NOT hold kq->kq_lock)
KernelError FiltHrTimerAttach(KNote& kn) {
    if (kn.kn_sdata == 0) {
        return KernelError::Fault;
    }
    KernelBintime bt{};
    std::memcpy(&bt, reinterpret_cast<const void*>(static_cast<uintptr_t>(kn.kn_sdata)),
                sizeof(bt));

    if ((kn.kn_kevent.flags & EvOneShot) == 0 || bt.sec >= 100 || bt.sec < 0) {
        return KernelError::Inval;
    }
    constexpr u64 MinHrTimerFrac = 1844674407370955ULL;
    if (bt.sec == 0 && bt.frac < MinHrTimerFrac) {
        bt.frac = MinHrTimerFrac;
    }

    auto* hr_callout = new HrCallout();
    if ((kn.kn_kevent.flags & EvOneShot) == 0) {
        hr_callout->flags = HrtPeriodic;
        hr_callout->period = bt;
    } else {
        hr_callout->flags = HrtOneshot;
    }
    hr_callout->callback = FiltHrTimerExpire;
    hr_callout->arg = &kn;
    kn.kn_hook = hr_callout;
    kn.kn_kevent.flags |= EvClear;
    kn.kn_kevent.data = 0;
    kn.kn_status &= ~KnDetached;
    HrtStart(hr_callout, &bt);
    return KernelError::Ok;
}

// Matches kernel.c filt_hrtimerdetach (0xffffffff82247a50; caller does NOT hold kq->kq_lock)
void FiltHrTimerDetach(KNote& kn) {
    auto* hr_callout = static_cast<HrCallout*>(kn.kn_hook);
    KQueue* kq = kn.kn_kq;
    if (hr_callout != nullptr && kq != nullptr) {
        MtxLock(&kq->kq_lock);
        if (HrtStop(hr_callout) != 0) {
            while (HrtIsFired(hr_callout)) {
                MtxUnlock(&kq->kq_lock);
                SleepqLock(&kn);
                MtxLock(&kq->kq_lock);
                if (!HrtIsFired(hr_callout)) {
                    MtxUnlock(&kq->kq_lock);
                    SleepqRelease(&kn);
                    MtxLock(&kq->kq_lock);
                    break;
                }
                MtxUnlock(&kq->kq_lock);
                SleepqAdd(&kn, &kq->kq_lock, "kq hrt", SleepqSleep, 0);
                SleepqWait(&kn, 0);
                MtxLock(&kq->kq_lock);
            }
        }
        kn.kn_status |= KnDetached;
        MtxUnlock(&kq->kq_lock);
        kn.kn_hook = nullptr;
        delete hr_callout;
    } else {
        kn.kn_status |= KnDetached;
    }
}

struct KernelSubscriber {
    u64 ident{};
    KQueue* kq{};
    KNote* kn{};
};

// Lock order: subscriber list mutex -> kq->kq_lock.
// DetachNote always runs with kq->kq_lock unlocked and removes the subscriber under the
// list mutex before kn or kq is freed, guaranteeing raw pointers stay valid.
struct SubscriberList {
    Mtx mtx{};
    std::vector<KernelSubscriber> entries;

    explicit SubscriberList(const char* name) {
        MtxInit(&mtx, name, nullptr, MtxDef);
    }
};

SubscriberList g_display_knotes{"display knlist"};
SubscriberList g_gc_knotes{"gc knlist"};
std::once_flag g_gc_irq_init_once;

bool IsValidGraphicsCoreEvent(u64 ident) {
    return (ident <= static_cast<u64>(Platform::InterruptId::Compute6RelMem)) ||
           ident == static_cast<u64>(Platform::InterruptId::GfxEop);
}

void OnGraphicsCoreIrq(Platform::InterruptId irq) {
    const u64 ident = static_cast<u64>(irq);
    std::vector<KQueue*> wakeups;
    MtxLock(&g_gc_knotes.mtx);
    for (const auto& sub : g_gc_knotes.entries) {
        if (sub.ident != ident) {
            continue;
        }
        MtxLock(&sub.kq->kq_lock);
        if ((sub.kq->kq_state & KqClosing) == 0 && (sub.kn->kn_status & KnDetached) == 0) {
            sub.kn->kn_kevent.data = static_cast<s64>(ident);
            if (ActivateNoteLocked(*sub.kq, sub.kn)) {
                wakeups.push_back(sub.kq);
            }
        }
        MtxUnlock(&sub.kq->kq_lock);
    }
    MtxUnlock(&g_gc_knotes.mtx);

    for (KQueue* kq : wakeups) {
        WakeupWchan(kq);
    }
}

void EnsureGcIrqHandlersRegistered() {
    std::call_once(g_gc_irq_init_once, [] {
        auto* irqc = Platform::IrqC::Instance();
        static constexpr Platform::InterruptId kGcIrqs[] = {
            Platform::InterruptId::Compute0RelMem, Platform::InterruptId::Compute1RelMem,
            Platform::InterruptId::Compute2RelMem, Platform::InterruptId::Compute3RelMem,
            Platform::InterruptId::Compute4RelMem, Platform::InterruptId::Compute5RelMem,
            Platform::InterruptId::Compute6RelMem, Platform::InterruptId::GfxEop,
        };
        for (const auto irq : kGcIrqs) {
            irqc->Register(irq, OnGraphicsCoreIrq, &g_gc_knotes);
        }
    });
}

KernelError FiltDisplayAttach(KQueue& kq, KNote& kn) {
    kn.kn_kevent.flags |= EvClear;
    kn.kn_status &= ~KnDetached;
    MtxLock(&g_display_knotes.mtx);
    g_display_knotes.entries.push_back(KernelSubscriber{
        .ident = kn.kn_kevent.ident,
        .kq = &kq,
        .kn = &kn,
    });
    MtxUnlock(&g_display_knotes.mtx);
    return KernelError::Ok;
}

KernelError FiltGraphicsCoreAttach(KQueue& kq, KNote& kn) {
    if (!IsValidGraphicsCoreEvent(kn.kn_kevent.ident)) {
        return KernelError::Inval;
    }
    EnsureGcIrqHandlersRegistered();
    kn.kn_kevent.flags |= EvClear;
    kn.kn_status &= ~KnDetached;
    MtxLock(&g_gc_knotes.mtx);
    g_gc_knotes.entries.push_back(KernelSubscriber{
        .ident = kn.kn_kevent.ident,
        .kq = &kq,
        .kn = &kn,
    });
    MtxUnlock(&g_gc_knotes.mtx);
    return KernelError::Ok;
}

// Matches kernel.c (*kn->kn_fop->f_detach)(kn).
// MUST be called with kq->kq_lock UNLOCKED (matching kernel.c:468970).
void DetachNote(KNote& kn) {
    if ((kn.kn_status & KnDetached) != 0) {
        return;
    }
    switch (kn.kn_kevent.filter) {
    case EvfiltTimer:
        FiltTimerDetach(kn);
        return;
    case EvfiltHrTimer:
        FiltHrTimerDetach(kn);
        return;
    case EvfiltDisplay:
        MtxLock(&g_display_knotes.mtx);
        std::erase_if(g_display_knotes.entries,
                      [&](const KernelSubscriber& sub) { return sub.kn == &kn; });
        MtxUnlock(&g_display_knotes.mtx);
        break;
    case EvfiltGraphicsCore:
        MtxLock(&g_gc_knotes.mtx);
        std::erase_if(g_gc_knotes.entries,
                      [&](const KernelSubscriber& sub) { return sub.kn == &kn; });
        MtxUnlock(&g_gc_knotes.mtx);
        break;
    default:
        break;
    }
    kn.kn_status |= KnDetached;
}

bool FilterEventReady(const KNote& kn) {
    switch (kn.kn_kevent.filter) {
    case EvfiltUser:
        return kn.kn_hookid != 0;
    case EvfiltTimer:
    case EvfiltHrTimer:
        return kn.kn_kevent.data != 0;
    case EvfiltDisplay:
    case EvfiltGraphicsCore:
        return (kn.kn_status & KnActive) != 0;
    case EvfiltRead:
    case EvfiltWrite:
    case EvfiltVnode:
        return (kn.kn_status & KnActive) != 0;
    default:
        return false;
    }
}

bool IsFdFilter(s16 filter) {
    return filter == EvfiltRead || filter == EvfiltWrite || filter == EvfiltVnode;
}

// Matches kernel.c kqueue_register (0xffffffff82243640)
KernelError KqueueRegister(KQueue* kq, Kevent& kev) {
    // kernel.c: if ((ushort)(kev->filter + 23) < 24)
    if (static_cast<u16>(kev.filter + 23) >= 24) {
        return KernelError::Inval;
    }

    if (IsFdFilter(kev.filter)) {
        auto* handles = Common::Singleton<Core::FileSys::HandleTable>::Instance();
        auto* file = handles->GetFile(static_cast<s32>(kev.ident));
        if (file == nullptr) {
            return KernelError::BadF;
        }
        if (file->type == Core::FileSys::FileType::Equeue &&
            static_cast<s32>(kev.ident) == kq->kq_fd) {
            return KernelError::Inval;
        }
    }

    const KNoteKey key{.ident = kev.ident, .filter = kev.filter};
    MtxLock(&kq->kq_lock);

    auto it = kq->kq_knotes.find(key);
    while (it != kq->kq_knotes.end() && (it->second->kn_status & KnInflux) != 0) {
        KqSleepInflux(*kq);
        it = kq->kq_knotes.find(key);
    }

    if (it == kq->kq_knotes.end()) {
        if ((kev.flags & EvAdd) == 0) {
            MtxUnlock(&kq->kq_lock);
            return KernelError::NoEnt;
        }

        auto kn_owned = std::make_unique<KNote>();
        KNote* kn = kn_owned.get();
        kn->kn_sfflags = kev.fflags;
        kn->kn_sdata = kev.data;
        kn->kn_kevent = kev;
        kn->kn_kevent.fflags = 0;
        kn->kn_kevent.data = 0;
        // kernel.c: *(byte *)&kn->kn_kevent.flags &= 0xf0 (strip EV_ADD|EV_DELETE|EV_ENABLE|EV_DISABLE)
        kn->kn_kevent.flags &= static_cast<u16>(~(EvAdd | EvDelete | EvEnable | EvDisable));
        kn->kn_kq = kq;
        kn->kn_status = KnInflux | KnDetached;

        kq->kq_knotes.emplace(key, std::move(kn_owned));
        MtxUnlock(&kq->kq_lock);

        KernelError err = KernelError::Ok;
        switch (kev.filter) {
        case EvfiltUser:
            err = FiltUserAttach(*kn);
            break;
        case EvfiltTimer:
            err = FiltTimerAttach(*kn);
            break;
        case EvfiltHrTimer:
            err = FiltHrTimerAttach(*kn);
            break;
        case EvfiltDisplay:
            err = FiltDisplayAttach(*kq, *kn);
            break;
        case EvfiltGraphicsCore:
            err = FiltGraphicsCoreAttach(*kq, *kn);
            break;
        case EvfiltRead:
        case EvfiltWrite:
        case EvfiltVnode:
            kn->kn_status &= ~KnDetached;
            break;
        default:
            LOG_WARNING(Core, "kqueue_register: unhandled filter {}", kev.filter);
            kn->kn_status &= ~KnDetached;
            break;
        }

        MtxLock(&kq->kq_lock);
        if (err != KernelError::Ok) {
            kq->kq_knotes.erase(key);
            const bool wake_flux = KqTakeFluxWakeupLocked(*kq);
            MtxUnlock(&kq->kq_lock);
            if (wake_flux) {
                WakeupWchan(&kq->kq_state);
            }
            return err;
        }

        kn->kn_status &= ~KnInflux;
        if ((kev.flags & EvDisable) != 0) {
            kn->kn_status |= KnDisabled;
        }
        bool wake_kq = false;
        if (FilterEventReady(*kn)) {
            wake_kq = ActivateNoteLocked(*kq, kn);
        }
        const bool wake_flux = KqTakeFluxWakeupLocked(*kq);
        MtxUnlock(&kq->kq_lock);

        if (wake_kq) {
            WakeupWchan(kq);
        }
        if (wake_flux) {
            WakeupWchan(&kq->kq_state);
        }
        return KernelError::Ok;
    }

    // Existing knote
    KNote* kn = it->second.get();
    if ((kev.flags & EvDelete) != 0) {
        // Matches kernel.c:466977: hold KnInflux across f_detach, then knote_drop
        kn->kn_status |= KnInflux;
        MtxUnlock(&kq->kq_lock);

        DetachNote(*kn);

        MtxLock(&kq->kq_lock);
        KqDequeue(*kq, kn);
        std::unique_ptr<KNote> kn_owned;
        if (auto drop_it = kq->kq_knotes.find(key);
            drop_it != kq->kq_knotes.end() && drop_it->second.get() == kn) {
            kn_owned = std::move(drop_it->second);
            kq->kq_knotes.erase(drop_it);
        }
        const bool wake_flux = KqTakeFluxWakeupLocked(*kq);
        MtxUnlock(&kq->kq_lock);

        kn_owned.reset();
        if (wake_flux) {
            WakeupWchan(&kq->kq_state);
        }
        return KernelError::Ok;
    }

    // Matches kernel.c:466920: update udata and f_touch / sfflags+sdata (never detach/reattach)
    kn->kn_kevent.udata = kev.udata;
    if (kev.filter == EvfiltUser) {
        FiltUserTouch(*kn, kev, 1);
    } else {
        kn->kn_sfflags = kev.fflags;
        kn->kn_sdata = kev.data;
    }

    bool wake_kq = false;
    if (FilterEventReady(*kn)) {
        wake_kq = ActivateNoteLocked(*kq, kn);
    }

    if ((kev.flags & EvDisable) != 0 && (kn->kn_status & KnDisabled) == 0) {
        kn->kn_status |= KnDisabled;
    }
    if ((kev.flags & EvEnable) != 0 && (kn->kn_status & KnDisabled) != 0) {
        kn->kn_status &= ~KnDisabled;
        if ((kn->kn_status & (KnActive | KnQueued)) == KnActive) {
            wake_kq = KqueueWakeupLocked(*kq, kn) || wake_kq;
        }
    }
    const bool wake_flux = KqTakeFluxWakeupLocked(*kq);
    MtxUnlock(&kq->kq_lock);

    if (wake_kq) {
        WakeupWchan(kq);
    }
    if (wake_flux) {
        WakeupWchan(&kq->kq_state);
    }
    return KernelError::Ok;
}

// Matches kernel.c kqueue_scan (0xffffffff82244950)
SyscallResult KqueueScan(KQueue* kq, Kevent* eventlist, s32 maxevents, const KernelTimespec* tsp) {
    if (maxevents <= 0) {
        return SyscallResult::Ok(0);
    }

    bool poll_only = false;
    u64 deadline_ns = 0;
    if (tsp != nullptr) {
        if (tsp->tv_sec < 0 || tsp->tv_nsec < 0 || tsp->tv_nsec >= 1000000000LL) {
            return SyscallResult::Err(KernelError::Inval);
        }
        if (tsp->tv_sec == 0 && tsp->tv_nsec == 0) {
            poll_only = true;
        } else {
            const u64 dur_ns = static_cast<u64>(tsp->tv_sec) * 1000000000ULL +
                               static_cast<u64>(tsp->tv_nsec);
            deadline_ns = MonotonicNowNs() + dur_ns;
        }
    }

    MtxLock(&kq->kq_lock);
    s32 nreturned = 0;

    for (;;) {
        if ((kq->kq_state & KqClosing) != 0) {
            MtxUnlock(&kq->kq_lock);
            return SyscallResult::Ok(static_cast<u64>(nreturned));
        }

        if (kq->kq_count == 0) {
            if (poll_only) {
                MtxUnlock(&kq->kq_lock);
                return SyscallResult::Ok(0);
            }
            if (tsp != nullptr) {
                const u64 now = MonotonicNowNs();
                if (now >= deadline_ns) {
                    MtxUnlock(&kq->kq_lock);
                    return SyscallResult::Ok(0);
                }
            }

            // Lock order: SleepqLock(kq) -> MtxLock(&kq->kq_lock)
            MtxUnlock(&kq->kq_lock);
            SleepqLock(kq);
            MtxLock(&kq->kq_lock);

            if (kq->kq_count > 0 || (kq->kq_state & KqClosing) != 0) {
                MtxUnlock(&kq->kq_lock);
                SleepqRelease(kq);
                MtxLock(&kq->kq_lock);
                continue;
            }

            kq->kq_state |= KqSleep;
            MtxUnlock(&kq->kq_lock);
            SleepqAdd(kq, &kq->kq_lock, "kqread", SleepqSleep | SleepqInterruptible, 0);
            KernelError sleep_err = KernelError::Ok;
            if (tsp == nullptr) {
                sleep_err = SleepqWaitSig(kq, 0);
            } else {
                const u64 now = MonotonicNowNs();
                const u64 rem_ns = now < deadline_ns ? (deadline_ns - now) : 1ULL;
                SleepqSetTimeoutNs(kq, rem_ns);
                sleep_err = SleepqTimedwaitSig(kq, 0);
                if (sleep_err == KernelError::WouldBlock) {
                    MtxLock(&kq->kq_lock);
                    if (kq->kq_count == 0) {
                        MtxUnlock(&kq->kq_lock);
                        return SyscallResult::Ok(0);
                    }
                    continue;
                }
            }
            if (sleep_err != KernelError::Ok) {
                return SyscallResult::Err(sleep_err == KernelError::Restart ? KernelError::Intr
                                                                            : sleep_err);
            }
            MtxLock(&kq->kq_lock);
            continue;
        }

        // Place stack marker at tail of active queue (matching kernel.c kqueue_scan)
        KNote marker{};
        marker.kn_status = KnMarker;
        KqEnqueue(*kq, &marker);

        while (nreturned < maxevents && kq->kq_head != nullptr) {
            KNote* kn = kq->kq_head;
            if (kn == &marker) {
                KqDequeue(*kq, &marker);
                break;
            }
            if ((kn->kn_status & KnMarker) != 0 || (kn->kn_status & KnInflux) != 0) {
                // Matches kernel.c:467652 / 467867: wait on kqflxwt for another scanner's
                // marker or an in-flux knote rather than reordering the queue.
                KqSleepInflux(*kq);
                continue;
            }

            KqDequeue(*kq, kn);

            if ((kn->kn_status & KnDisabled) != 0) {
                continue;
            }

            const u16 flags = kn->kn_kevent.flags;
            if ((flags & EvOneShot) != 0) {
                Kevent out{};
                if (kn->kn_kevent.filter == EvfiltUser) {
                    FiltUserTouch(*kn, out, 2);
                } else {
                    out = kn->kn_kevent;
                }
                const KNoteKey key{.ident = kn->kn_kevent.ident, .filter = kn->kn_kevent.filter};
                // Matches kernel.c:467710: hold KnInflux across f_detach, then knote_drop
                kn->kn_status |= KnInflux;
                MtxUnlock(&kq->kq_lock);

                DetachNote(*kn);

                MtxLock(&kq->kq_lock);
                std::unique_ptr<KNote> kn_owned;
                if (auto it = kq->kq_knotes.find(key);
                    it != kq->kq_knotes.end() && it->second.get() == kn) {
                    kn_owned = std::move(it->second);
                    kq->kq_knotes.erase(it);
                }
                const bool wake_flux = KqTakeFluxWakeupLocked(*kq);
                MtxUnlock(&kq->kq_lock);

                kn_owned.reset();
                if (wake_flux) {
                    WakeupWchan(&kq->kq_state);
                }
                eventlist[nreturned++] = out;
                MtxLock(&kq->kq_lock);
                continue;
            }

            // kernel.c: re-evaluate f_event(kn) before delivering non-oneshot events
            if (!FilterEventReady(*kn)) {
                kn->kn_status &= ~KnActive;
                continue;
            }

            Kevent out{};
            const bool is_user = kn->kn_kevent.filter == EvfiltUser;
            if (is_user) {
                FiltUserTouch(*kn, out, 2);
            } else {
                out = kn->kn_kevent;
            }

            // kernel.c: (flags & (EV_CLEAR | EV_DISPATCH)) == 0 -> re-enqueue behind marker
            if ((flags & (EvClear | EvDispatch)) == 0) {
                KqEnqueue(*kq, kn);
            } else {
                if (!is_user && (flags & EvClear) != 0) {
                    kn->kn_kevent.data = 0;
                    kn->kn_kevent.fflags = 0;
                }
                if ((flags & EvDispatch) != 0) {
                    kn->kn_status |= KnDisabled;
                }
                kn->kn_status &= ~KnActive;
            }

            eventlist[nreturned++] = out;
        }

        if ((marker.kn_status & KnQueued) != 0) {
            KqDequeue(*kq, &marker);
        }

        const bool wake_flux = KqTakeFluxWakeupLocked(*kq);
        if (nreturned > 0) {
            MtxUnlock(&kq->kq_lock);
            if (wake_flux) {
                WakeupWchan(&kq->kq_state);
            }
            return SyscallResult::Ok(static_cast<u64>(nreturned));
        }
        if (wake_flux) {
            MtxUnlock(&kq->kq_lock);
            WakeupWchan(&kq->kq_state);
            MtxLock(&kq->kq_lock);
        }
    }
}

SyscallResult CreateKQueueCommon(const char* name, bool is_ex) {
    std::string kq_name;
    if (name != nullptr) {
        // Matches kernel.c copyinstr(pstr, kq->name, 31, nullptr)
        const size_t len = strnlen(name, 31);
        kq_name.assign(name, len);
    }

    auto* handles = Common::Singleton<Core::FileSys::HandleTable>::Instance();
    const s32 fd = handles->CreateHandle();
    auto* file = handles->GetFile(fd);
    if (file == nullptr) {
        return SyscallResult::Err(KernelError::MFile);
    }
    file->type = Core::FileSys::FileType::Equeue;
    file->m_guest_name = kq_name.empty() ? ("kqueue" + std::to_string(fd)) : kq_name;

    auto* kq = new KQueue();
    kq->kq_fd = fd;
    kq->kq_name = file->m_guest_name;
    if (is_ex) {
        kq->kq_state |= KqEx;
    }

    MtxLock(&g_kqueue_table.mtx);
    g_kqueue_table.kqueues.emplace(fd, kq);
    MtxUnlock(&g_kqueue_table.mtx);

    LOG_DEBUG(Core, "sys_kqueue{}: created fd={} name='{}'", is_ex ? "ex" : "", fd,
              file->m_guest_name);
    return SyscallResult::Ok(static_cast<u64>(fd));
}

} // namespace

// Matches kernel.c sys_kqueue (362, 0xffffffff82243e20)
SyscallResult SysKqueue(KThread&) {
    return CreateKQueueCommon(nullptr, false);
}

// Matches kernel.c sys_kqueueex (583, 0xffffffff82244050)
SyscallResult SysKqueueex(KThread&, const char* name, s32) {
    return CreateKQueueCommon(name, true);
}

// Matches kernel.c sys_kevent (363, 0xffffffff82244320) -> kern_kevent
SyscallResult SysKevent(KThread&, s32 fd, const Kevent* changelist, s32 nchanges, Kevent* eventlist,
                        s32 nevents, const void* timeout) {
    KernelTimespec ts{};
    const KernelTimespec* tsp = nullptr;
    if (timeout != nullptr) {
        std::memcpy(&ts, timeout, sizeof(ts));
        tsp = &ts;
    }

    KQueue* kq = KqueueAcquire(fd);
    if (kq == nullptr) {
        return SyscallResult::Err(KernelError::BadF);
    }

    auto release = [&] { KqueueRelease(kq); };

    if (nchanges > 0 && changelist == nullptr) {
        release();
        return SyscallResult::Err(KernelError::Fault);
    }
    if (nevents > 0 && eventlist == nullptr) {
        release();
        return SyscallResult::Err(KernelError::Fault);
    }

    s32 nerrors = 0;
    s32 rem_events = nevents;

    for (s32 i = 0; i < nchanges; ++i) {
        Kevent kev = changelist[i];
        if (kev.filter == 0) {
            continue;
        }
        // kernel.c: *pbVar1 = *pbVar1 & 0xf (strip EV_SYSFLAGS)
        kev.flags &= static_cast<u16>(~EvSysFlags);
        const KernelError err = KqueueRegister(kq, kev);
        if (err != KernelError::Ok || (kev.flags & EvReceipt) != 0) {
            if (rem_events <= 0) {
                release();
                return SyscallResult::Err(err);
            }
            kev.flags = EvError;
            kev.data = static_cast<s64>(static_cast<u32>(err));
            eventlist[nerrors++] = kev;
            --rem_events;
        }
    }

    if (nerrors > 0) {
        release();
        return SyscallResult::Ok(static_cast<u64>(nerrors));
    }

    const SyscallResult res = KqueueScan(kq, eventlist, rem_events, tsp);
    release();
    return res;
}

// Matches kernel.c kqueue_close (0xffffffff82246a90)
KernelError KqueueClose(s32 fd) {
    MtxLock(&g_kqueue_table.mtx);
    const auto it = g_kqueue_table.kqueues.find(fd);
    if (it == g_kqueue_table.kqueues.end()) {
        MtxUnlock(&g_kqueue_table.mtx);
        return KernelError::BadF;
    }
    KQueue* kq = it->second;
    g_kqueue_table.kqueues.erase(it);
    MtxLock(&kq->kq_lock);
    MtxUnlock(&g_kqueue_table.mtx);

    kq->kq_refcnt += 1;
    kq->kq_state |= KqClosing;
    const bool wake_readers = (kq->kq_state & KqSleep) != 0;
    kq->kq_state &= ~KqSleep;

    // Drain all other in-flight kqueue_acquire holders (matching kernel.c "kqclose")
    while (kq->kq_refcnt > 1) {
        MtxUnlock(&kq->kq_lock);
        if (wake_readers) {
            WakeupWchan(kq);
        }
        SleepqLock(&kq->kq_refcnt);
        MtxLock(&kq->kq_lock);
        if (kq->kq_refcnt <= 1) {
            MtxUnlock(&kq->kq_lock);
            SleepqRelease(&kq->kq_refcnt);
            MtxLock(&kq->kq_lock);
            break;
        }
        MtxUnlock(&kq->kq_lock);
        SleepqAdd(&kq->kq_refcnt, &kq->kq_lock, "kqclose", SleepqSleep, 0);
        SleepqWait(&kq->kq_refcnt, 0);
        MtxLock(&kq->kq_lock);
    }

    // Detach and drop all remaining knotes with kq_lock unlocked (matching kernel.c:468970)
    while (!kq->kq_knotes.empty()) {
        auto kn_it = kq->kq_knotes.begin();
        auto kn_owned = std::move(kn_it->second);
        kq->kq_knotes.erase(kn_it);
        kn_owned->kn_status |= KnInflux;
        KqDequeue(*kq, kn_owned.get());
        MtxUnlock(&kq->kq_lock);

        DetachNote(*kn_owned);
        kn_owned.reset();

        MtxLock(&kq->kq_lock);
    }

    MtxUnlock(&kq->kq_lock);
    if (wake_readers) {
        WakeupWchan(kq);
    }
    delete kq;

    auto* handles = Common::Singleton<Core::FileSys::HandleTable>::Instance();
    if (auto* to_delete = handles->UnrefHandle(fd)) {
        to_delete->is_opened = false;
        delete to_delete;
    }
    return KernelError::Ok;
}

bool HasKqueue(s32 fd) {
    MtxLock(&g_kqueue_table.mtx);
    const bool found = g_kqueue_table.kqueues.contains(fd);
    MtxUnlock(&g_kqueue_table.mtx);
    return found;
}

void KqueueNotifyDisplay(u64 ident, u64 event_hint) {
    const auto hint = std::bit_cast<VideoOutEventHint>(event_hint);
    std::vector<KQueue*> wakeups;

    MtxLock(&g_display_knotes.mtx);
    for (const auto& sub : g_display_knotes.entries) {
        if (sub.ident != ident) {
            continue;
        }
        MtxLock(&sub.kq->kq_lock);
        if ((sub.kq->kq_state & KqClosing) == 0 && (sub.kn->kn_status & KnDetached) == 0) {
            if (event_hint != 0) {
                const auto event_data = std::bit_cast<VideoOutEventData>(sub.kn->kn_kevent.data);
                if (hint.event_id == sub.kn->kn_kevent.ident && sub.kn->kn_kevent.ident != 0xfe) {
                    const u64 time = Common::FencedRDTSC();
                    u64 counter = event_data.count;
                    if (counter != 0xf) {
                        ++counter;
                    }
                    sub.kn->kn_kevent.data =
                        static_cast<s64>((time & 0xfffULL) | (counter << 12) |
                                         (event_hint & 0xffffffffffff0000ULL));
                }
            }
            if (ActivateNoteLocked(*sub.kq, sub.kn)) {
                wakeups.push_back(sub.kq);
            }
        }
        MtxUnlock(&sub.kq->kq_lock);
    }
    MtxUnlock(&g_display_knotes.mtx);

    for (KQueue* kq : wakeups) {
        WakeupWchan(kq);
    }
}

} // namespace Core
