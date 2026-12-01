// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include <chrono>
#include <cstring>
#include <mutex>
#include <string>
#include <unordered_map>

#include "core/memory/condvar.h"
#include "core/memory/dynlib.h"
#include "core/memory/thr.h"
#include "core/memory/time.h"
#include "core/memory/mutex.h"
#include "core/memory/orbis_evf.h"
#include "core/memory/queue.h"
#include "core/memory/refcount.h"

namespace Core {

namespace {

constexpr u16 EvfIdType = 0x110;
constexpr size_t EvfMaxNameLen = 0x20;
constexpr size_t EvfMaxIdCount = 0x4000;

constexpr u32 EvfAttrFifo = 0x1;
constexpr u32 EvfAttrPrio = 0x2;
constexpr u32 EvfAttrSingle = 0x10;
constexpr u32 EvfAttrMulti = 0x20;
constexpr u32 EvfAttrOpen = 0x100;
constexpr u32 EvfAttrDeleting = 0x1000;
constexpr u32 EvfAttrValidMask =
    EvfAttrFifo | EvfAttrPrio | EvfAttrSingle | EvfAttrMulti | EvfAttrOpen;

constexpr u32 EvfWaitModeAnd = 0x1;
constexpr u32 EvfWaitModeOr = 0x2;
constexpr u32 EvfWaitModeClearAll = 0x10;
constexpr u32 EvfWaitModeClearPat = 0x20;
constexpr u32 EvfWaitFlagCanceled = 0x100;
constexpr u32 EvfWaitFlagDeleted = 0x200;

struct OrbisEvfWaiter : TailqEntry<OrbisEvfWaiter> {
    KThread* td{};
    u64 bpattern{};
    u64 rpattern{};
    u32 wait_mode{};
    bool woken{false};
    bool in_queue{false};
};

struct OrbisEvf : RefcountObject {
    u64 bit_pattern{};
    Mtx mtx;
    Cv cv;
    Tailq<OrbisEvfWaiter> waiters;
    u32 attr{};
    s32 wait_count{};
    s32 shared{};
    s32 pid{};

    OrbisEvf() {
        MtxInit(&mtx, "evf");
        CvInit(&cv, "evf");
    }

    ~OrbisEvf() override {
        CvDestroy(&cv);
        MtxDestroy(&mtx);
    }
};

// Matches kernel.c orbis_gnt.c global name table for EvfIdType (0x110).
struct EvfGnt {
    std::mutex mtx;
    std::unordered_map<std::string, RefcountPtr<OrbisEvf>> entries;
};

EvfGnt& GetEvfGnt() {
    static EvfGnt gnt;
    return gnt;
}

s32 IdAllocAndSet(NamedObjTable& table, std::string name, RefcountPtr<OrbisEvf> evf,
                  bool opened) {
    std::scoped_lock lk{table.mutex};
    for (size_t i = 0; i < table.entries.size(); ++i) {
        if (!table.entries[i].in_use) {
            table.entries[i] = NamedObjEntry{
                .name = std::move(name),
                .obj = evf.get(),
                .kobj = std::move(evf),
                .type = EvfIdType,
                .opened = opened,
                .in_use = true,
            };
            return static_cast<s32>(i + 1);
        }
    }
    if (table.entries.size() >= EvfMaxIdCount) {
        return -1;
    }
    table.entries.push_back(NamedObjEntry{
        .name = std::move(name),
        .obj = evf.get(),
        .kobj = std::move(evf),
        .type = EvfIdType,
        .opened = opened,
        .in_use = true,
    });
    return static_cast<s32>(table.entries.size());
}

RefcountPtr<OrbisEvf> IdLookup(NamedObjTable& table, s32 id, bool* out_opened = nullptr) {
    std::scoped_lock lk{table.mutex};
    if (id <= 0 || static_cast<size_t>(id) > table.entries.size()) {
        return nullptr;
    }
    const auto& entry = table.entries[static_cast<size_t>(id - 1)];
    if (!entry.in_use || entry.type != EvfIdType) {
        return nullptr;
    }
    if (out_opened) {
        *out_opened = entry.opened;
    }
    return StaticRefcountCast<OrbisEvf>(entry.kobj);
}

bool PatternMatches(u64 cur_pattern, u64 bit_pattern, u32 wait_mode) {
    if ((wait_mode & EvfWaitModeAnd) == 0) {
        return (cur_pattern & bit_pattern) != 0;
    }
    return (cur_pattern & bit_pattern) == bit_pattern;
}

void ApplyClear(OrbisEvf& evf, u64 bit_pattern, u32 wait_mode) {
    if ((wait_mode & EvfWaitModeClearAll) != 0) {
        evf.bit_pattern = 0;
    } else if ((wait_mode & EvfWaitModeClearPat) != 0) {
        evf.bit_pattern &= ~bit_pattern;
    }
}

// Matches kernel.c evf_wait (orbis_evf.c)
KernelError EvfWait(Proc& proc, OrbisEvf& evf, u64 bit_pattern, u32 wait_mode, u64* p_result_pat,
                    u32* p_timeout) {
    MtxLock(&evf.mtx);

    const u32 attr = evf.attr;
    if ((attr & EvfAttrDeleting) != 0) {
        MtxUnlock(&evf.mtx);
        return KernelError::Acces;
    }
    if ((attr & EvfAttrSingle) != 0 && evf.wait_count != 0) {
        MtxUnlock(&evf.mtx);
        return KernelError::Perm;
    }

    const u64 cur_pattern = evf.bit_pattern;
    if (PatternMatches(cur_pattern, bit_pattern, wait_mode)) {
        if (p_result_pat != nullptr) {
            *p_result_pat = cur_pattern;
        }
        ApplyClear(evf, bit_pattern, wait_mode);
        MtxUnlock(&evf.mtx);
        return KernelError::Ok;
    }

    KThread& td = CurThread(proc);
    OrbisEvfWaiter waiter{};
    waiter.td = &td;
    waiter.bpattern = bit_pattern;
    waiter.rpattern = 0;
    waiter.wait_mode = wait_mode;
    waiter.in_queue = true;

    if ((attr & EvfAttrFifo) == 0 && !evf.waiters.empty()) {
        bool inserted = false;
        for (auto& node : evf.waiters) {
            if (td.td_base_user_pri < node.td->td_base_user_pri) {
                evf.waiters.insert_before(node, waiter);
                inserted = true;
                break;
            }
        }
        if (!inserted) {
            evf.waiters.push_back(waiter);
        }
    } else {
        evf.waiters.push_back(waiter);
    }
    ++evf.wait_count;

    KernelError err = KernelError::Ok;
    if (p_timeout != nullptr) {
        using Clock = std::chrono::steady_clock;
        const u64 orig_us = *p_timeout;
        u64 remaining_ns = orig_us * 1000ULL;

        for (;;) {
            const KernelTimeval tv{
                .tv_sec = static_cast<s64>(remaining_ns / 1'000'000'000ULL),
                .tv_usec = static_cast<s64>((remaining_ns % 1'000'000'000ULL) / 1000ULL),
            };
            const auto t_start = Clock::now();
            const KernelError ret = CvTimedwaitSigProctime(&evf.cv, &evf.mtx, TvToHz(&tv));
            const u64 elapsed_ns = static_cast<u64>(
                std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now() - t_start)
                    .count());

            if ((ret != KernelError::WouldBlock && ret != KernelError::Ok) || waiter.woken) {
                const u64 elapsed_us = elapsed_ns / 1000ULL;
                *p_timeout = elapsed_us >= *p_timeout ? 0u
                                                      : static_cast<u32>(*p_timeout - elapsed_us);
                err = (ret == KernelError::Restart) ? KernelError::Intr : ret;
                break;
            }
            if (elapsed_ns >= remaining_ns) {
                *p_timeout = 0;
                err = KernelError::WouldBlock;
                break;
            }
            remaining_ns -= elapsed_ns;
            const u64 elapsed_us = elapsed_ns / 1000ULL;
            *p_timeout = elapsed_us >= *p_timeout ? 0u : static_cast<u32>(*p_timeout - elapsed_us);
        }
    } else {
        while (!waiter.woken) {
            err = CvWaitSig(&evf.cv, &evf.mtx);
            if (err != KernelError::Ok) {
                break;
            }
        }
    }

    KernelError out_err = KernelError::Ok;
    if (err != KernelError::Ok && !waiter.woken) {
        if (waiter.in_queue) {
            evf.waiters.remove(waiter);
            waiter.in_queue = false;
        }
        if (err == KernelError::WouldBlock) {
            err = KernelError::TimedOut;
            if (p_timeout != nullptr) {
                *p_timeout = 0;
            }
        }
        waiter.rpattern = evf.bit_pattern;
        out_err = err;
    }

    --evf.wait_count;
    if (evf.wait_count == 0 && (evf.attr & EvfAttrDeleting) != 0) {
        CvSignal(&evf.cv);
    }

    MtxUnlock(&evf.mtx);

    if (p_result_pat != nullptr) {
        *p_result_pat = waiter.rpattern;
    }

    if ((waiter.wait_mode & EvfWaitFlagCanceled) != 0) {
        return KernelError::Canceled;
    }
    if ((waiter.wait_mode & EvfWaitFlagDeleted) != 0) {
        return KernelError::Acces;
    }
    return out_err;
}

// Matches kernel.c evf_trywait (orbis_evf.c)
KernelError EvfTrywait(OrbisEvf& evf, u64 bit_pattern, u32 wait_mode, u64* p_res) {
    MtxLock(&evf.mtx);

    if ((evf.attr & EvfAttrDeleting) != 0) {
        MtxUnlock(&evf.mtx);
        return KernelError::Acces;
    }
    if ((evf.attr & EvfAttrSingle) != 0 && evf.wait_count != 0) {
        MtxUnlock(&evf.mtx);
        return KernelError::Perm;
    }

    const u64 cur_pattern = evf.bit_pattern;
    if (PatternMatches(cur_pattern, bit_pattern, wait_mode)) {
        if (p_res != nullptr) {
            *p_res = cur_pattern;
        }
        ApplyClear(evf, bit_pattern, wait_mode);
        MtxUnlock(&evf.mtx);
        return KernelError::Ok;
    }

    if (p_res != nullptr) {
        *p_res = cur_pattern;
    }
    MtxUnlock(&evf.mtx);
    return KernelError::Busy;
}

// Matches kernel.c evf_set (orbis_evf.c)
void EvfSet(OrbisEvf& evf, u64 bit_pattern) {
    MtxLock(&evf.mtx);

    if ((evf.attr & EvfAttrDeleting) != 0) {
        MtxUnlock(&evf.mtx);
        return;
    }

    evf.bit_pattern |= bit_pattern;

    OrbisEvfWaiter* w = evf.waiters.front();
    while (w != nullptr) {
        OrbisEvfWaiter* next = w->tqe_next;
        const u64 cur_pattern = evf.bit_pattern;

        if (PatternMatches(cur_pattern, w->bpattern, w->wait_mode)) {
            w->rpattern = cur_pattern;
            ApplyClear(evf, w->bpattern, w->wait_mode);
            evf.waiters.remove(*w);
            w->in_queue = false;
            w->woken = true;
            CvSignalTo(&evf.cv, w->td);
        }

        if (evf.bit_pattern == 0) {
            break;
        }
        w = next;
    }

    MtxUnlock(&evf.mtx);
}

// Matches kernel.c evf_cancel (orbis_evf.c)
s32 EvfCancel(OrbisEvf& evf, u64 set_pattern) {
    MtxLock(&evf.mtx);

    if ((evf.attr & EvfAttrDeleting) != 0) {
        MtxUnlock(&evf.mtx);
        return 0;
    }

    evf.bit_pattern = set_pattern;
    const s32 num_waiters = evf.wait_count;

    while (OrbisEvfWaiter* w = evf.waiters.pop_front()) {
        w->in_queue = false;
        w->wait_mode |= EvfWaitFlagCanceled;
        w->woken = true;
        CvSignalTo(&evf.cv, w->td);
    }

    MtxUnlock(&evf.mtx);
    return num_waiters;
}

// Matches kernel.c evf_delete (orbis_evf.c)
void EvfDelete(OrbisEvf& evf) {
    MtxLock(&evf.mtx);

    if ((evf.attr & EvfAttrDeleting) == 0) {
        evf.attr |= EvfAttrDeleting;
        while (OrbisEvfWaiter* w = evf.waiters.pop_front()) {
            w->in_queue = false;
            w->wait_mode |= EvfWaitFlagDeleted;
            w->woken = true;
            CvSignalTo(&evf.cv, w->td);
        }
        while (evf.wait_count != 0) {
            CvWait(&evf.cv, &evf.mtx);
        }
    }

    MtxUnlock(&evf.mtx);
}

} // namespace

// Matches kernel.c sys_evf_create (538)
SyscallResult SysEvfCreate(KThread& td, const char* name, u32 attr, u64 init_pattern) {
    auto& proc = *td.td_proc;
    if ((attr & ~EvfAttrValidMask) != 0 || (attr & (EvfAttrFifo | EvfAttrPrio)) == (EvfAttrFifo | EvfAttrPrio)) {
        return SyscallResult::Err(KernelError::Inval);
    }
    if ((attr & (EvfAttrFifo | EvfAttrPrio)) == 0) {
        attr |= EvfAttrFifo;
    }
    if ((attr & (EvfAttrSingle | EvfAttrMulti)) == (EvfAttrSingle | EvfAttrMulti)) {
        return SyscallResult::Err(KernelError::Inval);
    }
    if ((attr & (EvfAttrSingle | EvfAttrMulti)) == 0) {
        attr |= EvfAttrSingle;
    }
    if (name == nullptr) {
        return SyscallResult::Err(KernelError::Inval);
    }

    const size_t len = strnlen(name, EvfMaxNameLen);
    if (len >= EvfMaxNameLen) {
        return SyscallResult::Err(KernelError::NameTooLong);
    }
    std::string kname(name, len);

    auto evf = MakeRefcount<OrbisEvf>();
    evf->bit_pattern = init_pattern;
    evf->attr = attr;
    evf->pid = proc.p_pid;

    if ((attr & EvfAttrOpen) != 0) {
        auto& gnt = GetEvfGnt();
        std::scoped_lock lk{gnt.mtx};
        if (gnt.entries.contains(kname)) {
            return SyscallResult::Err(KernelError::Perm);
        }
        evf->shared = 1;
        gnt.entries.emplace(kname, evf);
    }

    const s32 id = IdAllocAndSet(proc.p_id_set, kname, evf, false);
    if (id == -1) {
        if ((attr & EvfAttrOpen) != 0) {
            auto& gnt = GetEvfGnt();
            std::scoped_lock lk{gnt.mtx};
            gnt.entries.erase(kname);
        }
        return SyscallResult::Err(KernelError::Again);
    }

    return SyscallResult::Ok(static_cast<u64>(id));
}

// Matches kernel.c sys_evf_delete (539)
KernelError SysEvfDelete(KThread& td, s32 id) {
    auto& proc = *td.td_proc;
    bool opened = false;
    auto evf = IdLookup(proc.p_id_set, id, &opened);
    if (!evf) {
        return KernelError::Srch;
    }
    if (opened) {
        return KernelError::Perm;
    }

    EvfDelete(*evf);

    std::string kname;
    bool removed = false;
    {
        auto& table = proc.p_id_set;
        std::scoped_lock lk{table.mutex};
        if (id > 0 && static_cast<size_t>(id) <= table.entries.size()) {
            auto& entry = table.entries[static_cast<size_t>(id - 1)];
            if (entry.in_use && entry.type == EvfIdType && entry.kobj == evf) {
                kname = std::move(entry.name);
                entry = {};
                removed = true;
            }
        }
    }

    if (removed && (evf->attr & EvfAttrOpen) != 0) {
        auto& gnt = GetEvfGnt();
        std::scoped_lock lk{gnt.mtx};
        auto it = gnt.entries.find(kname);
        if (it != gnt.entries.end() && it->second == evf) {
            gnt.entries.erase(it);
        }
        --evf->shared;
    }

    return KernelError::Ok;
}

// Matches kernel.c sys_evf_open (540)
SyscallResult SysEvfOpen(KThread& td, const char* name) {
    auto& proc = *td.td_proc;
    if (name == nullptr) {
        return SyscallResult::Err(KernelError::Fault);
    }

    const size_t len = strnlen(name, EvfMaxNameLen);
    if (len >= EvfMaxNameLen) {
        return SyscallResult::Err(KernelError::NameTooLong);
    }
    std::string kname(name, len);

    RefcountPtr<OrbisEvf> evf;
    {
        auto& gnt = GetEvfGnt();
        std::scoped_lock lk{gnt.mtx};
        auto it = gnt.entries.find(kname);
        if (it == gnt.entries.end()) {
            return SyscallResult::Err(KernelError::Srch);
        }
        evf = it->second;
        ++evf->shared;
    }

    const s32 id = IdAllocAndSet(proc.p_id_set, std::move(kname), evf, true);
    if (id == -1) {
        auto& gnt = GetEvfGnt();
        std::scoped_lock lk{gnt.mtx};
        --evf->shared;
        return SyscallResult::Err(KernelError::Again);
    }

    return SyscallResult::Ok(static_cast<u64>(id));
}

// Matches kernel.c sys_evf_close (541)
KernelError SysEvfClose(KThread& td, s32 id) {
    auto& proc = *td.td_proc;
    RefcountPtr<OrbisEvf> evf;
    {
        auto& table = proc.p_id_set;
        std::scoped_lock lk{table.mutex};
        if (id <= 0 || static_cast<size_t>(id) > table.entries.size()) {
            return KernelError::Srch;
        }
        auto& entry = table.entries[static_cast<size_t>(id - 1)];
        if (!entry.in_use || entry.type != EvfIdType) {
            return KernelError::Srch;
        }
        if (!entry.opened) {
            return KernelError::Perm;
        }
        evf = StaticRefcountCast<OrbisEvf>(entry.kobj);
        entry = {};
    }

    bool should_delete = false;
    {
        auto& gnt = GetEvfGnt();
        std::scoped_lock lk{gnt.mtx};
        --evf->shared;
        should_delete = (evf->shared == 0);
    }
    if (should_delete) {
        EvfDelete(*evf);
    }

    return KernelError::Ok;
}

// Matches kernel.c sys_evf_wait (542)
KernelError SysEvfWait(KThread& td, s32 id, u64 bit_pattern, u32 wait_mode, u64* p_res,
                       u32* p_timeout) {
    auto& proc = *td.td_proc;
    const u32 mode_cond = wait_mode & (EvfWaitModeAnd | EvfWaitModeOr);
    const u32 mode_clear = wait_mode & (EvfWaitModeClearAll | EvfWaitModeClearPat);
    if (mode_cond == 0 || mode_cond == (EvfWaitModeAnd | EvfWaitModeOr) ||
        mode_clear == (EvfWaitModeClearAll | EvfWaitModeClearPat) || bit_pattern == 0) {
        return KernelError::Inval;
    }

    u32 timeout = 0;
    if (p_timeout != nullptr) {
        timeout = *p_timeout;
    }

    auto evf = IdLookup(proc.p_id_set, id);
    if (!evf) {
        return KernelError::Srch;
    }

    u64 res = 0;
    const KernelError ret_w = EvfWait(proc, *evf, bit_pattern, wait_mode,
                                      p_res != nullptr ? &res : nullptr,
                                      p_timeout != nullptr ? &timeout : nullptr);
    if (p_res != nullptr) {
        *p_res = res;
    }
    if (p_timeout != nullptr) {
        *p_timeout = timeout;
    }
    return ret_w;
}

// Matches kernel.c sys_evf_trywait (543)
KernelError SysEvfTrywait(KThread& td, s32 id, u64 bit_pattern, u32 wait_mode, u64* p_res) {
    auto& proc = *td.td_proc;
    const u32 mode_cond = wait_mode & (EvfWaitModeAnd | EvfWaitModeOr);
    const u32 mode_clear = wait_mode & (EvfWaitModeClearAll | EvfWaitModeClearPat);
    if (mode_cond == 0 || mode_cond == (EvfWaitModeAnd | EvfWaitModeOr) ||
        mode_clear == (EvfWaitModeClearAll | EvfWaitModeClearPat) || bit_pattern == 0) {
        return KernelError::Inval;
    }

    auto evf = IdLookup(proc.p_id_set, id);
    if (!evf) {
        return KernelError::Srch;
    }

    u64 res = 0;
    const KernelError ret_w =
        EvfTrywait(*evf, bit_pattern, wait_mode, p_res != nullptr ? &res : nullptr);
    if (p_res != nullptr) {
        *p_res = res;
    }
    return ret_w;
}

// Matches kernel.c sys_evf_set (544)
KernelError SysEvfSet(KThread& td, s32 id, u64 bit_pattern) {
    auto& proc = *td.td_proc;
    auto evf = IdLookup(proc.p_id_set, id);
    if (!evf) {
        return KernelError::Srch;
    }

    EvfSet(*evf, bit_pattern);
    return KernelError::Ok;
}

// Matches kernel.c sys_evf_clear (545)
KernelError SysEvfClear(KThread& td, s32 id, u64 bit_pattern) {
    auto& proc = *td.td_proc;
    auto evf = IdLookup(proc.p_id_set, id);
    if (!evf) {
        return KernelError::Srch;
    }

    MtxLock(&evf->mtx);
    evf->bit_pattern &= bit_pattern;
    MtxUnlock(&evf->mtx);
    return KernelError::Ok;
}

// Matches kernel.c sys_evf_cancel (546)
KernelError SysEvfCancel(KThread& td, s32 id, u64 set_pattern, s32* p_num_wait) {
    auto& proc = *td.td_proc;
    auto evf = IdLookup(proc.p_id_set, id);
    if (!evf) {
        return KernelError::Srch;
    }

    const s32 num = EvfCancel(*evf, set_pattern);
    if (p_num_wait != nullptr) {
        *p_num_wait = num;
    }
    return KernelError::Ok;
}

} // namespace Core
