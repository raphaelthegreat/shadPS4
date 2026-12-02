// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include <atomic>
#include <bit>
#include <chrono>
#include <cstdlib>
#include <cstring>
#include <mutex>

#include "common/logging/log.h"
#include "common/rdtsc.h"
#include "common/singleton.h"
#include "core/file_sys/fs.h"
#include "core/memory/callout.h"
#include "core/memory/event.h"
#include "core/memory/hrtimer.h"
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
constexpr s32 EvfiltSysCount = 24;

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
constexpr u32 KnHaskqlock = 0x100u;

// kqueue kq_state bits (matching kernel.c)
constexpr u32 KqSleep = 0x02u;
constexpr u32 KqFluxWait = 0x04u;
constexpr u32 KqClosing = 0x10u;
constexpr u32 KqEx = 0x20000u;

constexpr u64 KqKnHashBuckets = 0x40;
constexpr s32 KqKnListStep = 0x100;
constexpr s32 KqNEventBatch = 8;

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

struct KQueue;
struct KNote;
struct KnList;

// Matches kernel.c struct kevent_copyops
struct KeventCopyOps {
    void* arg{nullptr};
    KernelError (*k_copyout)(void* arg, Kevent* kevp, s32 count){nullptr};
    KernelError (*k_copyin)(void* arg, Kevent* kevp, s32 count){nullptr};
};

struct KeventArgs {
    const Kevent* changelist{nullptr};
    Kevent* eventlist{nullptr};
};

// Matches kernel.c struct filterops
struct FilterOps {
    s32 f_isfd{};
    KernelError (*f_attach)(KNote*){nullptr};
    void (*f_detach)(KNote*){nullptr};
    s32 (*f_event)(KNote*, s64){nullptr};
    void (*f_touch)(KNote*, Kevent*, u32){nullptr};
};

struct SysFiltOpEntry {
    const FilterOps* fop{nullptr};
    s32 ref{0};
};

// Forward-declared for KnoteDrop
void KqueueFoRelease(s16 filter);

// Matches kernel.c struct knlist
struct KnList {
    Mtx kl_lock{};
    KNote* kl_list{nullptr};

    explicit KnList(const char* name) {
        MtxInit(&kl_lock, name, nullptr, MtxDef);
    }
};

// Matches kernel.c struct knote
struct KNote {
    KNote* kn_link{nullptr};     // kq_knlist[fd] or kq_knhash[hash] chain
    KNote* kn_selnext{nullptr};  // knlist chain
    KQueue* kn_kq{nullptr};
    KNote* kn_tqe_prev{nullptr}; // active FIFO queue prev
    KNote* kn_tqe_next{nullptr}; // active FIFO queue next
    const FilterOps* kn_fop{nullptr};
    KnList* kn_knlist{nullptr};
    u32 kn_status{KnDetached};
    u32 kn_sfflags{0};
    s64 kn_sdata{0};
    s32 kn_hookid{0};
    Kevent kn_kevent{};
    void* kn_hook{nullptr};
};

// Matches kernel.c struct kqueue
struct KQueue {
    Mtx kq_lock{};
    s32 kq_refcnt{0};
    s32 kq_fd{-1};
    u32 kq_state{0};
    s32 kq_count{0};
    char kq_name[32]{};

    // Intrusive FIFO active queue (matching kq_head in kernel.c)
    KNote* kq_head{nullptr};
    KNote* kq_tail{nullptr};

    // Per-fd knote array (grown in 0x100-entry chunks by KqueueExpand)
    s32 kq_knlistsize{0};
    KNote** kq_knlist{nullptr};

    // Non-fd knote hash table (allocated with 0x40 buckets by KqueueExpand)
    u64 kq_knhashmask{0};
    KNote** kq_knhash{nullptr};

    // Intrusive list link for global kqueue list (matching kq_list in kernel.c)
    KQueue* kq_list{nullptr};

    KQueue() {
        MtxInit(&kq_lock, "kqueue", nullptr, MtxDef);
    }

    ~KQueue() {
        std::free(kq_knlist);
        std::free(kq_knhash);
        MtxDestroy(&kq_lock);
    }
};

struct GlobalKqueueList {
    Mtx mtx{};
    KQueue* head{nullptr};

    GlobalKqueueList() {
        MtxInit(&mtx, "kqueue list", nullptr, MtxDef);
    }
};

GlobalKqueueList g_kqueue_list;

// Matches kernel.c KN_HASH(val, mask) = ((val >> 8) ^ val) & mask
u64 KnHash(u64 val, u64 mask) {
    return ((val >> 8) ^ val) & mask;
}

// Matches kernel.c knlist_add / knlist_remove
void KnListAdd(KnList* knl, KNote* kn) {
    MtxLock(&knl->kl_lock);
    kn->kn_selnext = knl->kl_list;
    knl->kl_list = kn;
    kn->kn_knlist = knl;
    MtxUnlock(&knl->kl_lock);
}

void KnListRemove(KnList* knl, KNote* kn) {
    MtxLock(&knl->kl_lock);
    KNote** pp = &knl->kl_list;
    while (*pp != nullptr) {
        if (*pp == kn) {
            *pp = kn->kn_selnext;
            kn->kn_selnext = nullptr;
            break;
        }
        pp = &(*pp)->kn_selnext;
    }
    kn->kn_knlist = nullptr;
    MtxUnlock(&knl->kl_lock);
}

// Matches kernel.c kqueue_acquire (0xffffffff82244680 / kern_event.c:0x641)
KQueue* KqueueAcquire(s32 fd) {
    MtxLock(&g_kqueue_list.mtx);
    KQueue* kq = g_kqueue_list.head;
    while (kq != nullptr && kq->kq_fd != fd) {
        kq = kq->kq_list;
    }
    if (kq == nullptr) {
        MtxUnlock(&g_kqueue_list.mtx);
        return nullptr;
    }
    MtxLock(&kq->kq_lock);
    MtxUnlock(&g_kqueue_list.mtx);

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

// Matches kernel.c kqueue_expand (0xffffffff82247b20)
KernelError KqueueExpand(KQueue* kq, const FilterOps* fops, u64 ident) {
    if (fops->f_isfd == 0) {
        if (kq->kq_knhashmask != 0) {
            return KernelError::Ok;
        }
        auto** hash = static_cast<KNote**>(std::calloc(KqKnHashBuckets, sizeof(KNote*)));
        if (hash == nullptr) {
            return KernelError::NoMem;
        }
        MtxLock(&kq->kq_lock);
        if (kq->kq_knhashmask == 0) {
            kq->kq_knhash = hash;
            kq->kq_knhashmask = KqKnHashBuckets - 1;
            hash = nullptr;
        }
        MtxUnlock(&kq->kq_lock);
        std::free(hash);
        return KernelError::Ok;
    }

    const s32 fd = static_cast<s32>(ident);
    if (fd < 0) {
        return KernelError::Inval;
    }
    if (kq->kq_knlistsize > fd) {
        return KernelError::Ok;
    }

    s32 size = kq->kq_knlistsize;
    while (size <= fd) {
        size += KqKnListStep;
    }
    auto** list = static_cast<KNote**>(std::malloc(static_cast<size_t>(size) * sizeof(KNote*)));
    if (list == nullptr) {
        return KernelError::NoMem;
    }
    MtxLock(&kq->kq_lock);
    KNote** old = list;
    if (kq->kq_knlistsize <= fd) {
        if (kq->kq_knlist != nullptr) {
            std::memcpy(list, kq->kq_knlist,
                        static_cast<size_t>(kq->kq_knlistsize) * sizeof(KNote*));
            old = kq->kq_knlist;
        } else {
            old = nullptr;
        }
        std::memset(list + kq->kq_knlistsize, 0,
                    static_cast<size_t>(size - kq->kq_knlistsize) * sizeof(KNote*));
        kq->kq_knlistsize = size;
        kq->kq_knlist = list;
    }
    MtxUnlock(&kq->kq_lock);
    std::free(old);
    return KernelError::Ok;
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

// Sleeps on &kq.kq_state until KqFluxWait is woken, re-checking still_blocked under both locks
// to prevent a lost wakeup across the kq_lock -> SleepqLock handoff.
// Caller holds kq.kq_lock on entry and on return.
template <typename Pred>
void KqSleepInflux(KQueue& kq, const char* wmesg, Pred&& still_blocked) {
    MtxUnlock(&kq.kq_lock);
    SleepqLock(&kq.kq_state);
    MtxLock(&kq.kq_lock);
    if (!still_blocked()) {
        MtxUnlock(&kq.kq_lock);
        SleepqRelease(&kq.kq_state);
        MtxLock(&kq.kq_lock);
        return;
    }
    kq.kq_state |= KqFluxWait;
    MtxUnlock(&kq.kq_lock);
    SleepqAdd(&kq.kq_state, &kq.kq_lock, wmesg, SleepqSleep, 0);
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

// Matches kernel.c knote_attach (inline in kqueue_register, kernel.c:467113)
// Caller holds kq->kq_lock. Returns false if table was not expanded.
bool KnoteAttachLocked(KQueue* kq, KNote* kn) {
    KNote** head = nullptr;
    if (kn->kn_fop->f_isfd == 0) {
        if (kq->kq_knhash == nullptr) {
            return false;
        }
        head = &kq->kq_knhash[KnHash(kn->kn_kevent.ident, kq->kq_knhashmask)];
    } else {
        if (static_cast<u64>(kq->kq_knlistsize) <= kn->kn_kevent.ident) {
            return false;
        }
        head = &kq->kq_knlist[kn->kn_kevent.ident];
    }
    kn->kn_link = *head;
    *head = kn;
    return true;
}

// Matches kernel.c knote_drop (0xffffffff82246090)
// Caller does NOT hold kq->kq_lock.
void KnoteDrop(KNote* kn) {
    KQueue* kq = kn->kn_kq;
    MtxLock(&kq->kq_lock);

    KNote** pp = nullptr;
    if (kn->kn_fop->f_isfd == 0) {
        if (kq->kq_knhash != nullptr) {
            pp = &kq->kq_knhash[KnHash(kn->kn_kevent.ident, kq->kq_knhashmask)];
        }
    } else {
        if (kq->kq_knlist != nullptr && kn->kn_kevent.ident < static_cast<u64>(kq->kq_knlistsize)) {
            pp = &kq->kq_knlist[kn->kn_kevent.ident];
        }
    }
    if (pp != nullptr) {
        while (*pp != nullptr) {
            if (*pp == kn) {
                *pp = kn->kn_link;
                kn->kn_link = nullptr;
                break;
            }
            pp = &(*pp)->kn_link;
        }
    }

    if ((kn->kn_status & KnQueued) != 0) {
        KqDequeue(*kq, kn);
    }
    const bool wake_flux = KqTakeFluxWakeupLocked(*kq);
    MtxUnlock(&kq->kq_lock);

    if (wake_flux) {
        WakeupWchan(&kq->kq_state);
    }
    KqueueFoRelease(kn->kn_kevent.filter);
    kn->kn_fop = nullptr;
    delete kn;
}

// Matches kernel.c filt_nullattach / filt_nolock / filt_null
KernelError FiltNullAttach(KNote* kn) {
    LOG_WARNING(Core, "kqueue_register: unhandled filter {}", kn->kn_kevent.filter);
    kn->kn_status &= ~KnDetached;
    return KernelError::Ok;
}

void FiltNullDetach(KNote* kn) {
    kn->kn_status |= KnDetached;
}

s32 FiltNullEvent(KNote*, s64) {
    return 0;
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

// Matches kernel.c filt_userattach / filt_userdetach / filt_user / filt_usertouch
KernelError FiltUserAttach(KNote* kn) {
    kn->kn_hookid = static_cast<s32>((kn->kn_sfflags >> 24) & 1u);
    kn->kn_status &= ~KnDetached;
    return KernelError::Ok;
}

void FiltUserDetach(KNote* kn) {
    kn->kn_status |= KnDetached;
}

s32 FiltUserEvent(KNote* kn, s64) {
    return kn->kn_hookid != 0 ? 1 : 0;
}

void FiltUserTouch(KNote* kn, Kevent* kev, u32 type) {
    if (type == 2) {
        *kev = kn->kn_kevent;
        kev->fflags = kn->kn_sfflags;
        kev->data = kn->kn_sdata;
        if ((kn->kn_kevent.flags & EvClear) != 0) {
            kn->kn_hookid = 0;
            kn->kn_kevent.data = 0;
            kn->kn_kevent.fflags = 0;
        }
        return;
    }

    // type == 1 (register / modify)
    const u32 ff = kev->fflags;
    if ((ff & NoteTrigger) != 0) {
        kn->kn_hookid = 1;
    }
    const u32 ffval = ff & NoteFfLagsMask;
    kev->fflags = ffval;
    switch (ff & NoteFfCtrlMask) {
    case NoteFfAnd:
        kn->kn_sfflags &= ffval;
        break;
    case NoteFfOr:
        kn->kn_sfflags |= ffval;
        break;
    case NoteFfCopy:
        kn->kn_sfflags = ffval;
        break;
    default:
        break;
    }
    kn->kn_sdata = kev->data;
    if ((kev->flags & EvClear) != 0) {
        kn->kn_hookid = 0;
        kn->kn_kevent.data = 0;
        kn->kn_kevent.fflags = 0;
    }
}

constexpr s32 KqCalloutMax = 4 * 1024;
std::atomic<s32> g_kq_ncallouts{0};

// Matches kernel.c filt_timerattach (0xffffffff82247270; caller does NOT hold kq->kq_lock)
KernelError FiltTimerAttach(KNote* kn) {
    if (g_kq_ncallouts.fetch_add(1, std::memory_order_acq_rel) >= KqCalloutMax) {
        g_kq_ncallouts.fetch_sub(1, std::memory_order_acq_rel);
        return KernelError::NoMem;
    }
    kn->kn_kevent.flags |= EvClear;
    kn->kn_status &= ~KnDetached;
    auto* calloutp = new Callout();
    CalloutInit(calloutp, true);
    kn->kn_hook = calloutp;
    // kernel.c: tvtohz() always returns >= 1 tick; avoid 0ms busy-loop on periodic timers
    const s64 ms = kn->kn_sdata > 0 ? kn->kn_sdata : 1;
    const u64 interval_ns = static_cast<u64>(ms) * 1000000ULL;
    kn->kn_kevent.data = 0;
    CalloutResetNs(calloutp, interval_ns, FiltTimerExpire, kn);
    return KernelError::Ok;
}

// Matches kernel.c filt_timerdetach (0xffffffff82247340; caller does NOT hold kq->kq_lock)
void FiltTimerDetach(KNote* kn) {
    auto* calloutp = static_cast<Callout*>(kn->kn_hook);
    if (calloutp != nullptr) {
        CalloutDrain(calloutp);
        delete calloutp;
        kn->kn_hook = nullptr;
        g_kq_ncallouts.fetch_sub(1, std::memory_order_acq_rel);
    }
    kn->kn_status |= KnDetached;
}

s32 FiltTimerEvent(KNote* kn, s64) {
    return kn->kn_kevent.data != 0 ? 1 : 0;
}

// Matches kernel.c filt_hrtimerattach (0xffffffff822479c0; caller does NOT hold kq->kq_lock)
KernelError FiltHrTimerAttach(KNote* kn) {
    if (kn->kn_sdata == 0) {
        return KernelError::Fault;
    }
    KernelBintime bt{};
    std::memcpy(&bt, reinterpret_cast<const void*>(static_cast<uintptr_t>(kn->kn_sdata)),
                sizeof(bt));

    if ((kn->kn_kevent.flags & EvOneShot) == 0 || bt.sec >= 100 || bt.sec < 0) {
        return KernelError::Inval;
    }
    constexpr u64 MinHrTimerFrac = 1844674407370955ULL;
    if (bt.sec == 0 && bt.frac < MinHrTimerFrac) {
        bt.frac = MinHrTimerFrac;
    }

    auto* hr_callout = new HrCallout();
    if ((kn->kn_kevent.flags & EvOneShot) == 0) {
        hr_callout->flags = HrtPeriodic;
        hr_callout->period = bt;
    } else {
        hr_callout->flags = HrtOneshot;
    }
    hr_callout->callback = FiltHrTimerExpire;
    hr_callout->arg = kn;
    kn->kn_hook = hr_callout;
    kn->kn_kevent.flags |= EvClear;
    kn->kn_kevent.data = 0;
    kn->kn_status &= ~KnDetached;
    HrtStart(hr_callout, &bt);
    return KernelError::Ok;
}

// Matches kernel.c filt_hrtimerdetach (0xffffffff82247a50; caller does NOT hold kq->kq_lock)
void FiltHrTimerDetach(KNote* kn) {
    auto* hr_callout = static_cast<HrCallout*>(kn->kn_hook);
    KQueue* kq = kn->kn_kq;
    if (hr_callout != nullptr && kq != nullptr) {
        MtxLock(&kq->kq_lock);
        if (HrtStop(hr_callout) != 0) {
            while (HrtIsFired(hr_callout)) {
                MtxUnlock(&kq->kq_lock);
                SleepqLock(kn);
                MtxLock(&kq->kq_lock);
                if (!HrtIsFired(hr_callout)) {
                    MtxUnlock(&kq->kq_lock);
                    SleepqRelease(kn);
                    MtxLock(&kq->kq_lock);
                    break;
                }
                MtxUnlock(&kq->kq_lock);
                SleepqAdd(kn, &kq->kq_lock, "kq hrt", SleepqSleep, 0);
                SleepqWait(kn, 0);
                MtxLock(&kq->kq_lock);
            }
        }
        kn->kn_status |= KnDetached;
        MtxUnlock(&kq->kq_lock);
        kn->kn_hook = nullptr;
        delete hr_callout;
    } else {
        kn->kn_status |= KnDetached;
    }
}

// Lock order: KnList::kl_lock -> KQueue::kq_lock.
KnList g_display_knlist{"display knlist"};
KnList g_gc_knlist{"gc knlist"};
std::once_flag g_gc_irq_init_once;

bool IsValidGraphicsCoreEvent(u64 ident) {
    return (ident <= static_cast<u64>(Platform::InterruptId::Compute6RelMem)) ||
           ident == static_cast<u64>(Platform::InterruptId::GfxEop);
}

void OnGraphicsCoreIrq(Platform::InterruptId irq) {
    const u64 ident = static_cast<u64>(irq);
    MtxLock(&g_gc_knlist.kl_lock);
    for (KNote* kn = g_gc_knlist.kl_list; kn != nullptr; kn = kn->kn_selnext) {
        if (kn->kn_kevent.ident != ident) {
            continue;
        }
        KQueue* kq = kn->kn_kq;
        MtxLock(&kq->kq_lock);
        bool wake = false;
        if ((kq->kq_state & KqClosing) == 0 && (kn->kn_status & KnDetached) == 0) {
            kn->kn_kevent.data = static_cast<s64>(ident);
            wake = ActivateNoteLocked(*kq, kn);
        }
        MtxUnlock(&kq->kq_lock);
        if (wake) {
            WakeupWchan(kq);
        }
    }
    MtxUnlock(&g_gc_knlist.kl_lock);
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
            irqc->Register(irq, OnGraphicsCoreIrq, &g_gc_knlist);
        }
    });
}

KernelError FiltDisplayAttach(KNote* kn) {
    kn->kn_kevent.flags |= EvClear;
    kn->kn_status &= ~KnDetached;
    KnListAdd(&g_display_knlist, kn);
    return KernelError::Ok;
}

void FiltDisplayDetach(KNote* kn) {
    KnListRemove(&g_display_knlist, kn);
    kn->kn_status |= KnDetached;
}

KernelError FiltGraphicsCoreAttach(KNote* kn) {
    if (!IsValidGraphicsCoreEvent(kn->kn_kevent.ident)) {
        return KernelError::Inval;
    }
    EnsureGcIrqHandlersRegistered();
    kn->kn_kevent.flags |= EvClear;
    kn->kn_status &= ~KnDetached;
    KnListAdd(&g_gc_knlist, kn);
    return KernelError::Ok;
}

void FiltGraphicsCoreDetach(KNote* kn) {
    KnListRemove(&g_gc_knlist, kn);
    kn->kn_status |= KnDetached;
}

s32 FiltActiveEvent(KNote* kn, s64) {
    return (kn->kn_status & KnActive) != 0 ? 1 : 0;
}

KernelError FiltFdStubAttach(KNote* kn) {
    kn->kn_status &= ~KnDetached;
    return KernelError::Ok;
}

// Matches kernel.c filterops definitions
constexpr FilterOps g_null_filtops{0, FiltNullAttach, FiltNullDetach, FiltNullEvent, nullptr};
constexpr FilterOps g_fd_filtops{1, FiltFdStubAttach, FiltNullDetach, FiltActiveEvent, nullptr};
constexpr FilterOps g_user_filtops{0, FiltUserAttach, FiltUserDetach, FiltUserEvent, FiltUserTouch};
constexpr FilterOps g_timer_filtops{0, FiltTimerAttach, FiltTimerDetach, FiltTimerEvent, nullptr};
constexpr FilterOps g_hrtimer_filtops{0, FiltHrTimerAttach, FiltHrTimerDetach, FiltTimerEvent,
                                      nullptr};
constexpr FilterOps g_display_filtops{0, FiltDisplayAttach, FiltDisplayDetach, FiltActiveEvent,
                                      nullptr};
constexpr FilterOps g_gc_filtops{0, FiltGraphicsCoreAttach, FiltGraphicsCoreDetach, FiltActiveEvent,
                                 nullptr};

// Matches kernel.c filterops_lock + sysfilt_ops[24] indexed by ~filter
struct FilterOpsTable {
    Mtx lock{};
    SysFiltOpEntry entries[EvfiltSysCount]{};

    FilterOpsTable() {
        MtxInit(&lock, "filterops lock", nullptr, MtxDef);
        entries[~EvfiltRead].fop = &g_fd_filtops;
        entries[~EvfiltWrite].fop = &g_fd_filtops;
        entries[~EvfiltVnode].fop = &g_fd_filtops;
        entries[~EvfiltTimer].fop = &g_timer_filtops;
        entries[~EvfiltUser].fop = &g_user_filtops;
        entries[~EvfiltDisplay].fop = &g_display_filtops;
        entries[~EvfiltGraphicsCore].fop = &g_gc_filtops;
        entries[~EvfiltHrTimer].fop = &g_hrtimer_filtops;
    }
};

FilterOpsTable g_filterops_table;

// Matches kernel.c kqueue_fo_find (inline in kqueue_register, kernel.c:466898)
const FilterOps* KqueueFoFind(s16 filter) {
    if (static_cast<u16>(filter + 23) >= EvfiltSysCount) {
        return nullptr;
    }
    const s16 idx = static_cast<s16>(~filter);
    MtxLock(&g_filterops_table.lock);
    SysFiltOpEntry& entry = g_filterops_table.entries[idx];
    ++entry.ref;
    if (entry.fop == nullptr) {
        entry.fop = &g_null_filtops;
    }
    const FilterOps* fop = entry.fop;
    MtxUnlock(&g_filterops_table.lock);
    return fop;
}

// Matches kernel.c kqueue_fo_release (kernel.c:467169 / 468484)
void KqueueFoRelease(s16 filter) {
    if (static_cast<u16>(filter + 23) >= EvfiltSysCount) {
        return;
    }
    const s16 idx = static_cast<s16>(~filter);
    MtxLock(&g_filterops_table.lock);
    --g_filterops_table.entries[idx].ref;
    MtxUnlock(&g_filterops_table.lock);
}

// Finds a knote in kq_knlist or kq_knhash. Caller holds kq->kq_lock.
KNote* FindKnoteLocked(KQueue* kq, const FilterOps* fops, u64 ident, s16 filter) {
    KNote* kn = nullptr;
    if (fops->f_isfd == 0) {
        if (kq->kq_knhashmask != 0) {
            kn = kq->kq_knhash[KnHash(ident, kq->kq_knhashmask)];
            while (kn != nullptr) {
                if (kn->kn_kevent.ident == ident && kn->kn_kevent.filter == filter) {
                    return kn;
                }
                kn = kn->kn_link;
            }
        }
        return nullptr;
    }
    if (ident < static_cast<u64>(kq->kq_knlistsize)) {
        kn = kq->kq_knlist[ident];
        while (kn != nullptr) {
            if (kn->kn_kevent.filter == filter) {
                return kn;
            }
            kn = kn->kn_link;
        }
    }
    return nullptr;
}

// Matches kernel.c kqueue_register (0xffffffff82243640)
KernelError KqueueRegister(KQueue* kq, Kevent& kev) {
    const FilterOps* fops = KqueueFoFind(kev.filter);
    if (fops == nullptr) {
        return KernelError::Inval;
    }
    bool release_fops = true;

    KNote* tkn = new KNote();
    KernelError err = KernelError::Ok;

    for (;;) {
        if (fops->f_isfd != 0) {
            auto* handles = Common::Singleton<Core::FileSys::HandleTable>::Instance();
            auto* file = handles->GetFile(static_cast<s32>(kev.ident));
            if (file == nullptr) {
                err = KernelError::BadF;
                break;
            }
            if ((kev.flags & EvAdd) != 0) {
                err = KqueueExpand(kq, fops, kev.ident);
                if (err != KernelError::Ok) {
                    break;
                }
            }
            if (file->type == Core::FileSys::FileType::Equeue &&
                static_cast<s32>(kev.ident) == kq->kq_fd) {
                err = KernelError::Inval;
                break;
            }
        } else if ((kev.flags & EvAdd) != 0) {
            err = KqueueExpand(kq, fops, kev.ident);
            if (err != KernelError::Ok) {
                break;
            }
        }

        MtxLock(&kq->kq_lock);
        KNote* kn = FindKnoteLocked(kq, fops, kev.ident, kev.filter);
        if (kn != nullptr && (kn->kn_status & KnInflux) != 0) {
            KqSleepInflux(*kq, "kqflxwt", [&] {
                KNote* cur = FindKnoteLocked(kq, fops, kev.ident, kev.filter);
                return cur != nullptr && (cur->kn_status & KnInflux) != 0;
            });
            MtxUnlock(&kq->kq_lock);
            continue;
        }

        if (kn == nullptr) {
            if ((kev.flags & EvAdd) == 0) {
                MtxUnlock(&kq->kq_lock);
                err = KernelError::NoEnt;
                break;
            }

            kn = tkn;
            tkn = nullptr;
            kn->kn_kq = kq;
            kn->kn_fop = fops;
            kn->kn_sfflags = kev.fflags;
            kn->kn_sdata = kev.data;
            kn->kn_kevent = kev;
            kn->kn_kevent.fflags = 0;
            kn->kn_kevent.data = 0;
            // kernel.c: *(byte *)&kn->kn_kevent.flags &= 0xf0
            kn->kn_kevent.flags &= static_cast<u16>(~(EvAdd | EvDelete | EvEnable | EvDisable));
            kn->kn_status = KnInflux | KnDetached;

            if (!KnoteAttachLocked(kq, kn)) {
                MtxUnlock(&kq->kq_lock);
                delete kn;
                err = KernelError::NoMem;
                break;
            }
            // Filterops reference now owned by kn (released in KnoteDrop)
            release_fops = false;
            MtxUnlock(&kq->kq_lock);

            err = kn->kn_fop->f_attach(kn);
            if (err != KernelError::Ok) {
                KnoteDrop(kn);
                break;
            }

            // Matches kernel.c:467134: lock kn->kn_knlist before f_event
            if (kn->kn_knlist != nullptr) {
                MtxLock(&kn->kn_knlist->kl_lock);
            }
        } else {
            // Existing knote
            if ((kev.flags & EvDelete) != 0) {
                // Matches kernel.c:466977: hold KnInflux across f_detach, then knote_drop
                kn->kn_status |= KnInflux;
                MtxUnlock(&kq->kq_lock);
                if ((kn->kn_status & KnDetached) == 0) {
                    kn->kn_fop->f_detach(kn);
                }
                KnoteDrop(kn);
                err = KernelError::Ok;
                break;
            }

            // Matches kernel.c:466920: unlock kq_lock, lock kn_knlist, update udata + f_touch
            kn->kn_status |= KnInflux | KnHaskqlock;
            MtxUnlock(&kq->kq_lock);
            if (kn->kn_knlist != nullptr) {
                MtxLock(&kn->kn_knlist->kl_lock);
            }
            kn->kn_kevent.udata = kev.udata;
            if (fops->f_isfd == 0 && fops->f_touch != nullptr) {
                fops->f_touch(kn, &kev, 1);
            } else {
                kn->kn_sfflags = kev.fflags;
                kn->kn_sdata = kev.data;
            }
        }

        // Matches kernel.c:466945 (LAB_ffffffff82243ca7): shared f_event + enable/disable tail
        const s32 event = kn->kn_fop->f_event(kn, 0);
        MtxLock(&kq->kq_lock);
        bool wake_kq = false;
        if (event != 0) {
            wake_kq = ActivateNoteLocked(*kq, kn);
        }
        kn->kn_status &= ~(KnInflux | KnHaskqlock);
        if (kn->kn_knlist != nullptr) {
            MtxUnlock(&kn->kn_knlist->kl_lock);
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
        err = KernelError::Ok;
        break;
    }

    delete tkn;
    if (release_fops) {
        KqueueFoRelease(kev.filter);
    }
    return err;
}

// Matches kernel.c kevent_copyout / kevent_copyin
KernelError KeventCopyout(void* arg, Kevent* kevp, s32 count) {
    auto* uap = static_cast<KeventArgs*>(arg);
    if (count > 0) {
        if (uap->eventlist == nullptr) {
            return KernelError::Fault;
        }
        std::memcpy(uap->eventlist, kevp, static_cast<size_t>(count) * sizeof(Kevent));
        uap->eventlist += count;
    }
    return KernelError::Ok;
}

KernelError KeventCopyin(void* arg, Kevent* kevp, s32 count) {
    auto* uap = static_cast<KeventArgs*>(arg);
    if (count > 0) {
        if (uap->changelist == nullptr) {
            return KernelError::Fault;
        }
        std::memcpy(kevp, uap->changelist, static_cast<size_t>(count) * sizeof(Kevent));
        uap->changelist += count;
    }
    return KernelError::Ok;
}

// Matches kernel.c kqueue_scan (0xffffffff82244950)
SyscallResult KqueueScan(KQueue* kq, s32 maxevents, const KeventCopyOps* k_ops,
                         const KernelTimespec* tsp, Kevent* keva) {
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
    s32 count = maxevents;
    s32 nkev = 0;
    KernelError copy_err = KernelError::Ok;

    for (;;) {
        if ((kq->kq_state & KqClosing) != 0) {
            MtxUnlock(&kq->kq_lock);
            return SyscallResult::Ok(static_cast<u64>(maxevents - count));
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

        while (count > 0 && kq->kq_head != nullptr) {
            KNote* kn = kq->kq_head;
            if (kn == &marker) {
                KqDequeue(*kq, &marker);
                break;
            }
            if ((kn->kn_status & KnMarker) != 0 || (kn->kn_status & KnInflux) != 0) {
                // Flush pending batch before sleeping (matching kernel.c:467698)
                if (nkev != 0) {
                    const bool wake_flux = KqTakeFluxWakeupLocked(*kq);
                    MtxUnlock(&kq->kq_lock);
                    if (wake_flux) {
                        WakeupWchan(&kq->kq_state);
                    }
                    copy_err = k_ops->k_copyout(k_ops->arg, keva, nkev);
                    nkev = 0;
                    MtxLock(&kq->kq_lock);
                    if (copy_err != KernelError::Ok) {
                        break;
                    }
                    continue;
                }
                // Matches kernel.c:467652 / 467867: wait on kqflxwt for another scanner's
                // marker or an in-flux knote rather than reordering the queue.
                KqSleepInflux(*kq, "kqflxwt", [&] {
                    KNote* head = kq->kq_head;
                    return head != nullptr && head != &marker &&
                           ((head->kn_status & KnMarker) != 0 ||
                            (head->kn_status & KnInflux) != 0);
                });
                continue;
            }

            KqDequeue(*kq, kn);

            if ((kn->kn_status & KnDisabled) != 0) {
                continue;
            }

            const u16 flags = kn->kn_kevent.flags;
            if ((flags & EvOneShot) != 0) {
                Kevent out{};
                if (kn->kn_fop->f_touch != nullptr) {
                    kn->kn_fop->f_touch(kn, &out, 2);
                } else {
                    out = kn->kn_kevent;
                }
                // Matches kernel.c:467710: hold KnInflux across f_detach, then knote_drop
                kn->kn_status |= KnInflux;
                MtxUnlock(&kq->kq_lock);
                if ((kn->kn_status & KnDetached) == 0) {
                    kn->kn_fop->f_detach(kn);
                }
                KnoteDrop(kn);
                keva[nkev++] = out;
                --count;
                MtxLock(&kq->kq_lock);
            } else {
                // Matches kernel.c:467780: lock kn->kn_knlist (if any) across f_event
                KnList* knl = kn->kn_knlist;
                s32 ready = 0;
                if (knl != nullptr) {
                    kn->kn_status |= KnInflux;
                    MtxUnlock(&kq->kq_lock);
                    MtxLock(&knl->kl_lock);
                    ready = kn->kn_fop->f_event(kn, 0);
                    MtxLock(&kq->kq_lock);
                    MtxUnlock(&knl->kl_lock);
                    kn->kn_status &= ~KnInflux;
                } else {
                    ready = kn->kn_fop->f_event(kn, 0);
                }

                if (ready == 0) {
                    kn->kn_status &= ~KnActive;
                    continue;
                }

                Kevent out{};
                const bool has_touch = kn->kn_fop->f_touch != nullptr;
                if (has_touch) {
                    kn->kn_fop->f_touch(kn, &out, 2);
                } else {
                    out = kn->kn_kevent;
                }

                // kernel.c: (flags & (EV_CLEAR | EV_DISPATCH)) == 0 -> re-enqueue behind marker
                if ((flags & (EvClear | EvDispatch)) == 0) {
                    KqEnqueue(*kq, kn);
                } else {
                    if (!has_touch && (flags & EvClear) != 0) {
                        kn->kn_kevent.data = 0;
                        kn->kn_kevent.fflags = 0;
                    }
                    if ((flags & EvDispatch) != 0) {
                        kn->kn_status |= KnDisabled;
                    }
                    kn->kn_status &= ~KnActive;
                }

                keva[nkev++] = out;
                --count;
            }

            // Flush full 8-element batch (matching kernel.c:467735)
            if (nkev == KqNEventBatch) {
                const bool wake_flux = KqTakeFluxWakeupLocked(*kq);
                MtxUnlock(&kq->kq_lock);
                if (wake_flux) {
                    WakeupWchan(&kq->kq_state);
                }
                copy_err = k_ops->k_copyout(k_ops->arg, keva, nkev);
                nkev = 0;
                MtxLock(&kq->kq_lock);
                if (copy_err != KernelError::Ok) {
                    break;
                }
            }
        }

        if ((marker.kn_status & KnQueued) != 0) {
            KqDequeue(*kq, &marker);
        }

        const bool wake_flux = KqTakeFluxWakeupLocked(*kq);
        if (nkev != 0 || count != maxevents || copy_err != KernelError::Ok) {
            MtxUnlock(&kq->kq_lock);
            if (wake_flux) {
                WakeupWchan(&kq->kq_state);
            }
            if (nkev != 0 && copy_err == KernelError::Ok) {
                copy_err = k_ops->k_copyout(k_ops->arg, keva, nkev);
            }
            if (copy_err != KernelError::Ok) {
                return SyscallResult::Err(copy_err);
            }
            return SyscallResult::Ok(static_cast<u64>(maxevents - count));
        }
        if (wake_flux) {
            MtxUnlock(&kq->kq_lock);
            WakeupWchan(&kq->kq_state);
            MtxLock(&kq->kq_lock);
        }
    }
}

// Matches kernel.c kern_kevent (0xffffffff82244680)
SyscallResult KernKevent(s32 fd, s32 nchanges, s32 nevents, const KeventCopyOps* k_ops,
                         const KernelTimespec* timeout) {
    KQueue* kq = KqueueAcquire(fd);
    if (kq == nullptr) {
        return SyscallResult::Err(KernelError::BadF);
    }

    Kevent keva[KqNEventBatch]{};
    s32 nerrors = 0;
    s32 rem_events = nevents;
    s32 rem_changes = nchanges;
    KernelError err = KernelError::Ok;

    while (rem_changes > 0) {
        const s32 n = rem_changes < KqNEventBatch ? rem_changes : KqNEventBatch;
        err = k_ops->k_copyin(k_ops->arg, keva, n);
        if (err != KernelError::Ok) {
            KqueueRelease(kq);
            return SyscallResult::Err(err);
        }
        for (s32 i = 0; i < n; ++i) {
            Kevent& kev = keva[i];
            if (kev.filter == 0) {
                continue;
            }
            // kernel.c: *pbVar1 = *pbVar1 & 0xf (strip EV_SYSFLAGS)
            kev.flags &= static_cast<u16>(~EvSysFlags);
            err = KqueueRegister(kq, kev);
            if (err != KernelError::Ok || (kev.flags & EvReceipt) != 0) {
                if (rem_events <= 0) {
                    KqueueRelease(kq);
                    return SyscallResult::Err(err);
                }
                kev.flags = EvError;
                kev.data = static_cast<s64>(static_cast<u32>(err));
                const KernelError out_err = k_ops->k_copyout(k_ops->arg, &kev, 1);
                if (out_err != KernelError::Ok) {
                    KqueueRelease(kq);
                    return SyscallResult::Err(out_err);
                }
                --rem_events;
                ++nerrors;
            }
        }
        rem_changes -= n;
    }

    if (nerrors > 0) {
        KqueueRelease(kq);
        return SyscallResult::Ok(static_cast<u64>(nerrors));
    }

    const SyscallResult res = KqueueScan(kq, rem_events, k_ops, timeout, keva);
    KqueueRelease(kq);
    return res;
}

SyscallResult KernKqueue(const char* name, bool is_ex) {
    char kq_name[32]{};
    if (name != nullptr) {
        // Matches kernel.c:467302 copyinstr(pstr, kq->name, 31, nullptr)
        constexpr size_t MaxKqNameLen = 31;
        const size_t len = strnlen(name, MaxKqNameLen);
        if (len >= MaxKqNameLen) {
            return SyscallResult::Err(KernelError::NameTooLong);
        }
        std::memcpy(kq_name, name, len);
        kq_name[len] = '\0';
    }

    auto* handles = Common::Singleton<Core::FileSys::HandleTable>::Instance();
    const s32 fd = handles->CreateHandle();
    auto* file = handles->GetFile(fd);
    if (file == nullptr) {
        return SyscallResult::Err(KernelError::MFile);
    }
    file->type = Core::FileSys::FileType::Equeue;
    if (kq_name[0] != '\0') {
        file->m_guest_name = kq_name;
    } else {
        file->m_guest_name = "kqueue" + std::to_string(fd);
    }

    auto* kq = new KQueue();
    kq->kq_fd = fd;
    std::memcpy(kq->kq_name, kq_name, sizeof(kq->kq_name));
    if (is_ex) {
        kq->kq_state |= KqEx;
    }

    MtxLock(&g_kqueue_list.mtx);
    kq->kq_list = g_kqueue_list.head;
    g_kqueue_list.head = kq;
    MtxUnlock(&g_kqueue_list.mtx);

    LOG_DEBUG(Core, "sys_kqueue{}: created fd={} name='{}'", is_ex ? "ex" : "", fd,
              file->m_guest_name);
    return SyscallResult::Ok(static_cast<u64>(fd));
}

} // namespace

// Matches kernel.c sys_kqueue (362, 0xffffffff82243e20)
SyscallResult SysKqueue(KThread&) {
    return KernKqueue(nullptr, false);
}

// Matches kernel.c sys_kqueueex (583, 0xffffffff82244050)
SyscallResult SysKqueueex(KThread&, const char* name, s32) {
    return KernKqueue(name, true);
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

    KeventArgs uap{.changelist = changelist, .eventlist = eventlist};
    const KeventCopyOps k_ops{
        .arg = &uap,
        .k_copyout = KeventCopyout,
        .k_copyin = KeventCopyin,
    };
    return KernKevent(fd, nchanges, nevents, &k_ops, tsp);
}

// Matches kernel.c kqueue_close (0xffffffff82246a90 / FUN_ffffffff82246880)
KernelError KqueueClose(s32 fd) {
    MtxLock(&g_kqueue_list.mtx);
    KQueue** pp = &g_kqueue_list.head;
    while (*pp != nullptr && (*pp)->kq_fd != fd) {
        pp = &(*pp)->kq_list;
    }
    if (*pp == nullptr) {
        MtxUnlock(&g_kqueue_list.mtx);
        return KernelError::BadF;
    }
    KQueue* kq = *pp;
    *pp = kq->kq_list;
    kq->kq_list = nullptr;
    MtxLock(&kq->kq_lock);
    MtxUnlock(&g_kqueue_list.mtx);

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

    // Drain kq_knlist (matching kernel.c:468960 "kqclo1")
    for (s32 i = 0; i < kq->kq_knlistsize; ++i) {
        while (kq->kq_knlist[i] != nullptr) {
            KNote* kn = kq->kq_knlist[i];
            if ((kn->kn_status & KnInflux) != 0) {
                KqSleepInflux(*kq, "kqclo1", [&] {
                    return kq->kq_knlist[i] != nullptr &&
                           (kq->kq_knlist[i]->kn_status & KnInflux) != 0;
                });
                continue;
            }
            kn->kn_status |= KnInflux;
            MtxUnlock(&kq->kq_lock);
            if ((kn->kn_status & KnDetached) == 0) {
                kn->kn_fop->f_detach(kn);
            }
            KnoteDrop(kn);
            MtxLock(&kq->kq_lock);
        }
    }

    // Drain kq_knhash (matching kernel.c:468989 "kqclo2")
    if (kq->kq_knhashmask != 0) {
        for (u64 i = 0; i <= kq->kq_knhashmask; ++i) {
            while (kq->kq_knhash[i] != nullptr) {
                KNote* kn = kq->kq_knhash[i];
                if ((kn->kn_status & KnInflux) != 0) {
                    KqSleepInflux(*kq, "kqclo2", [&] {
                        return kq->kq_knhash[i] != nullptr &&
                               (kq->kq_knhash[i]->kn_status & KnInflux) != 0;
                    });
                    continue;
                }
                kn->kn_status |= KnInflux;
                MtxUnlock(&kq->kq_lock);
                if ((kn->kn_status & KnDetached) == 0) {
                    kn->kn_fop->f_detach(kn);
                }
                KnoteDrop(kn);
                MtxLock(&kq->kq_lock);
            }
        }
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

// Matches kernel.c knote_fdclose (detaches and drops all fd-backed knotes for fd)
void KnoteFdClose(s32 fd) {
    if (fd < 0) {
        return;
    }
    for (;;) {
        KQueue* target = nullptr;
        MtxLock(&g_kqueue_list.mtx);
        for (KQueue* kq = g_kqueue_list.head; kq != nullptr; kq = kq->kq_list) {
            MtxLock(&kq->kq_lock);
            if ((kq->kq_state & KqClosing) == 0 && fd < kq->kq_knlistsize &&
                kq->kq_knlist[fd] != nullptr) {
                ++kq->kq_refcnt;
                target = kq;
                MtxUnlock(&kq->kq_lock);
                break;
            }
            MtxUnlock(&kq->kq_lock);
        }
        MtxUnlock(&g_kqueue_list.mtx);

        if (target == nullptr) {
            return;
        }

        MtxLock(&target->kq_lock);
        while (fd < target->kq_knlistsize && target->kq_knlist[fd] != nullptr) {
            KNote* kn = target->kq_knlist[fd];
            if ((kn->kn_status & KnInflux) != 0) {
                KqSleepInflux(*target, "kqfdcl", [&] {
                    return fd < target->kq_knlistsize && target->kq_knlist[fd] != nullptr &&
                           (target->kq_knlist[fd]->kn_status & KnInflux) != 0;
                });
                continue;
            }
            kn->kn_status |= KnInflux;
            MtxUnlock(&target->kq_lock);
            if ((kn->kn_status & KnDetached) == 0) {
                kn->kn_fop->f_detach(kn);
            }
            KnoteDrop(kn);
            MtxLock(&target->kq_lock);
        }
        MtxUnlock(&target->kq_lock);
        KqueueRelease(target);
    }
}

bool HasKqueue(s32 fd) {
    MtxLock(&g_kqueue_list.mtx);
    bool found = false;
    for (KQueue* kq = g_kqueue_list.head; kq != nullptr; kq = kq->kq_list) {
        if (kq->kq_fd == fd) {
            found = true;
            break;
        }
    }
    MtxUnlock(&g_kqueue_list.mtx);
    return found;
}

void KqueueNotifyDisplay(u64 ident, u64 event_hint) {
    const auto hint = std::bit_cast<VideoOutEventHint>(event_hint);

    MtxLock(&g_display_knlist.kl_lock);
    for (KNote* kn = g_display_knlist.kl_list; kn != nullptr; kn = kn->kn_selnext) {
        if (kn->kn_kevent.ident != ident) {
            continue;
        }
        KQueue* kq = kn->kn_kq;
        MtxLock(&kq->kq_lock);
        bool wake = false;
        if ((kq->kq_state & KqClosing) == 0 && (kn->kn_status & KnDetached) == 0) {
            if (event_hint != 0) {
                const auto event_data = std::bit_cast<VideoOutEventData>(kn->kn_kevent.data);
                if (hint.event_id == kn->kn_kevent.ident && kn->kn_kevent.ident != 0xfe) {
                    const u64 time = Common::FencedRDTSC();
                    u64 counter = event_data.count;
                    if (counter != 0xf) {
                        ++counter;
                    }
                    kn->kn_kevent.data =
                        static_cast<s64>((time & 0xfffULL) | (counter << 12) |
                                         (event_hint & 0xffffffffffff0000ULL));
                }
            }
            wake = ActivateNoteLocked(*kq, kn);
        }
        MtxUnlock(&kq->kq_lock);
        if (wake) {
            WakeupWchan(kq);
        }
    }
    MtxUnlock(&g_display_knlist.kl_lock);
}

} // namespace Core
