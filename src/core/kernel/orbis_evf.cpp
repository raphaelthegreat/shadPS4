// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include <cstring>
#include <mutex>
#include <string>
#include <unordered_map>

#include "common/enum.h"
#include "core/kernel/condvar.h"
#include "core/kernel/dynlib.h"
#include "core/kernel/mutex.h"
#include "core/kernel/orbis_evf.h"
#include "core/kernel/orbis_idt.h"
#include "core/kernel/queue.h"
#include "core/kernel/refcount.h"
#include "core/kernel/thr.h"
#include "core/kernel/time.h"

namespace Core {

namespace {

constexpr IdObjType EvfIdType = static_cast<IdObjType>(0x110);
constexpr size_t EvfMaxNameLen = 0x20;

enum class EvfAttr : u32 {
    None = 0,
    Fifo = 0x1,
    Prio = 0x2,
    Single = 0x10,
    Multi = 0x20,
    Open = 0x100,
    Deleting = 0x1000,
    QueueMask = Fifo | Prio,
    WaitMask = Single | Multi,
    ValidMask = Fifo | Prio | Single | Multi | Open,
};
DECLARE_ENUM_FLAG_OPERATORS(EvfAttr)

enum class EvfWaitMode : u32 {
    None = 0,
    And = 0x1,
    Or = 0x2,
    ClearAll = 0x10,
    ClearPat = 0x20,
    Canceled = 0x100,
    Deleted = 0x200,
    CondMask = And | Or,
    ClearMask = ClearAll | ClearPat,
};
DECLARE_ENUM_FLAG_OPERATORS(EvfWaitMode)

struct OrbisEvfWaiter : TailqEntry<OrbisEvfWaiter> {
    KThread* td{};
    u64 bpattern{};
    u64 rpattern{};
    EvfWaitMode wait_mode{EvfWaitMode::None};
    bool woken{false};
    bool in_queue{false};
};

struct OrbisEvf : RefcountObject {
    u64 bit_pattern{};
    Mtx mtx;
    Cv cv;
    Tailq<OrbisEvfWaiter> waiters;
    std::string name;
    EvfAttr attr{EvfAttr::None};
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

bool PatternMatches(u64 cur_pattern, u64 bit_pattern, EvfWaitMode wait_mode) {
    if (False(wait_mode & EvfWaitMode::And)) {
        return (cur_pattern & bit_pattern) != 0;
    }
    return (cur_pattern & bit_pattern) == bit_pattern;
}

void ApplyClear(OrbisEvf& evf, u64 bit_pattern, EvfWaitMode wait_mode) {
    if (True(wait_mode & EvfWaitMode::ClearAll)) {
        evf.bit_pattern = 0;
    } else if (True(wait_mode & EvfWaitMode::ClearPat)) {
        evf.bit_pattern &= ~bit_pattern;
    }
}

// Matches kernel.c evf_wait (orbis_evf.c)
KernelError EvfWait(Proc& proc, OrbisEvf& evf, u64 bit_pattern, EvfWaitMode wait_mode,
                    u64* p_result_pat, u32* p_timeout) {
    MtxLock(&evf.mtx);

    const EvfAttr attr = evf.attr;
    if (True(attr & EvfAttr::Deleting)) {
        MtxUnlock(&evf.mtx);
        return KernelError::Acces;
    }
    if (True(attr & EvfAttr::Single) && evf.wait_count != 0) {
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

    if (False(attr & EvfAttr::Fifo) && !evf.waiters.empty()) {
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
        KernelTimespec rem{
            .tv_sec = static_cast<s64>(*p_timeout / 1'000'000U),
            .tv_nsec = static_cast<s64>((*p_timeout % 1'000'000U) * 1000U),
        };
        KernelTimespec t_elapsed{};

        for (;;) {
            const KernelTimeval tv{
                .tv_sec = rem.tv_sec,
                .tv_usec = rem.tv_nsec / 1000,
            };
            KernelTimespec t_start{};
            KernelTimespec t_end{};
            NanouptimeWithSuspend(td, &t_start);
            const KernelError ret = CvTimedwaitSigProctime(&evf.cv, &evf.mtx, TvToHz(&tv));
            NanouptimeWithSuspend(td, &t_end);

            t_elapsed.tv_sec = t_end.tv_sec - t_start.tv_sec;
            t_elapsed.tv_nsec = t_end.tv_nsec - t_start.tv_nsec;
            if (t_elapsed.tv_nsec < 0) {
                t_elapsed.tv_sec -= 1;
                t_elapsed.tv_nsec += 1'000'000'000LL;
            }

            if ((ret != KernelError::WouldBlock && ret != KernelError::Ok) || waiter.woken) {
                err = (ret == KernelError::Restart) ? KernelError::Intr : ret;
                break;
            }
            if (rem.tv_sec < t_elapsed.tv_sec ||
                (rem.tv_sec == t_elapsed.tv_sec && rem.tv_nsec <= t_elapsed.tv_nsec)) {
                err = KernelError::WouldBlock;
                break;
            }
            rem.tv_sec -= t_elapsed.tv_sec;
            rem.tv_nsec -= t_elapsed.tv_nsec;
            if (rem.tv_nsec < 0) {
                rem.tv_sec -= 1;
                rem.tv_nsec += 1'000'000'000LL;
            }
        }

        const u64 elapsed_us = static_cast<u64>(t_elapsed.tv_sec) * 1'000'000ULL +
                               static_cast<u64>(t_elapsed.tv_nsec / 1000);
        *p_timeout = elapsed_us >= *p_timeout ? 0U : static_cast<u32>(*p_timeout - elapsed_us);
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
    if (evf.wait_count == 0 && True(evf.attr & EvfAttr::Deleting)) {
        CvSignal(&evf.cv);
    }

    MtxUnlock(&evf.mtx);

    if (p_result_pat != nullptr) {
        *p_result_pat = waiter.rpattern;
    }

    if (True(waiter.wait_mode & EvfWaitMode::Canceled)) {
        return KernelError::Canceled;
    }
    if (True(waiter.wait_mode & EvfWaitMode::Deleted)) {
        return KernelError::Acces;
    }
    return out_err;
}

// Matches kernel.c evf_trywait (orbis_evf.c)
KernelError EvfTrywait(OrbisEvf& evf, u64 bit_pattern, EvfWaitMode wait_mode, u64* p_res) {
    MtxLock(&evf.mtx);

    if (True(evf.attr & EvfAttr::Deleting)) {
        MtxUnlock(&evf.mtx);
        return KernelError::Acces;
    }
    if (True(evf.attr & EvfAttr::Single) && evf.wait_count != 0) {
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

    if (True(evf.attr & EvfAttr::Deleting)) {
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

    if (True(evf.attr & EvfAttr::Deleting)) {
        MtxUnlock(&evf.mtx);
        return 0;
    }

    evf.bit_pattern = set_pattern;
    const s32 num_waiters = evf.wait_count;

    while (OrbisEvfWaiter* w = evf.waiters.pop_front()) {
        w->in_queue = false;
        w->wait_mode |= EvfWaitMode::Canceled;
        w->woken = true;
    }
    CvBroadcastPri(&evf.cv, 0);

    MtxUnlock(&evf.mtx);
    return num_waiters;
}

// Matches kernel.c evf_delete (orbis_evf.c)
void EvfDelete(OrbisEvf& evf) {
    MtxLock(&evf.mtx);

    if (False(evf.attr & EvfAttr::Deleting)) {
        evf.attr |= EvfAttr::Deleting;
        while (OrbisEvfWaiter* w = evf.waiters.pop_front()) {
            w->in_queue = false;
            w->wait_mode |= EvfWaitMode::Deleted;
            w->woken = true;
        }
        CvBroadcastPri(&evf.cv, 0);
        while (evf.wait_count != 0) {
            CvWaitSig(&evf.cv, &evf.mtx);
        }
    }

    MtxUnlock(&evf.mtx);
}

} // namespace

// Matches kernel.c sys_evf_create (538)
SyscallResult SysEvfCreate(KThread& td, const char* name, u32 raw_attr, u64 init_pattern) {
    auto& proc = *td.td_proc;
    auto attr = static_cast<EvfAttr>(raw_attr);
    if (True(attr & ~EvfAttr::ValidMask) || (attr & EvfAttr::QueueMask) == EvfAttr::QueueMask) {
        return SyscallResult::Err(KernelError::Inval);
    }
    if (False(attr & EvfAttr::QueueMask)) {
        attr |= EvfAttr::Fifo;
    }
    if ((attr & EvfAttr::WaitMask) == EvfAttr::WaitMask) {
        return SyscallResult::Err(KernelError::Inval);
    }
    if (False(attr & EvfAttr::WaitMask)) {
        attr |= EvfAttr::Single;
    }
    if (name == nullptr) {
        return SyscallResult::Err(KernelError::Inval);
    }

    const size_t len = strnlen(name, EvfMaxNameLen);
    if (len >= EvfMaxNameLen) {
        return SyscallResult::Err(KernelError::NameTooLong);
    }

    auto evf = MakeRefcount<OrbisEvf>();
    evf->name.assign(name, len);
    evf->bit_pattern = init_pattern;
    evf->attr = attr;

    auto& table = proc.p_id_set;
    IdTableEntry* entry{};
    const s32 id = table.Alloc(&entry);
    if (id < 0) {
        return SyscallResult::Err(KernelError::Again);
    }

    if (True(attr & EvfAttr::Open)) {
        evf->shared = 1;
        auto& gnt = GetEvfGnt();
        std::scoped_lock lk{gnt.mtx};
        if (gnt.entries.contains(evf->name)) {
            table.Free(static_cast<u32>(id), entry);
            table.Unlock(entry);
            return SyscallResult::Err(KernelError::Perm);
        }
        gnt.entries.emplace(evf->name, evf);
    } else {
        evf->shared = 0;
    }

    evf->pid = proc.p_pid;
    const char* name_ptr = evf->name.c_str();
    table.Set(entry, EvfIdType, std::move(evf), name_ptr);
    table.Unlock(entry);

    return SyscallResult::Ok(static_cast<u64>(id));
}

// Matches kernel.c sys_evf_delete (539)
KernelError SysEvfDelete(KThread& td, s32 id) {
    auto& table = td.td_proc->p_id_set;
    IdTableEntry* entry{};
    void* data = table.RLock(static_cast<u32>(id), EvfIdType, &entry);
    if (!data) {
        return KernelError::Srch;
    }
    if (IdTable::IsOpened(entry)) {
        table.Unlock(entry);
        return KernelError::Perm;
    }

    EvfDelete(*static_cast<OrbisEvf*>(data));
    table.Unlock(entry);

    data = table.WLock(static_cast<u32>(id), EvfIdType, &entry);
    if (data != nullptr) {
        auto evf = StaticRefcountCast<OrbisEvf>(entry->kobj);
        table.Free(static_cast<u32>(id), entry);
        table.Unlock(entry);

        if (True(evf->attr & EvfAttr::Open)) {
            auto& gnt = GetEvfGnt();
            std::scoped_lock lk{gnt.mtx};
            auto it = gnt.entries.find(evf->name);
            if (it != gnt.entries.end() && it->second == evf) {
                gnt.entries.erase(it);
            }
            --evf->shared;
        }
    }

    return KernelError::Ok;
}

// Matches kernel.c sys_evf_open (540)
SyscallResult SysEvfOpen(KThread& td, const char* name) {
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

    auto& table = td.td_proc->p_id_set;
    IdTableEntry* entry{};
    const s32 id = table.Alloc(&entry);
    if (id < 0) {
        auto& gnt = GetEvfGnt();
        std::scoped_lock lk{gnt.mtx};
        --evf->shared;
        return SyscallResult::Err(KernelError::Again);
    }

    const char* name_ptr = evf->name.c_str();
    table.SetOpen(entry, EvfIdType, std::move(evf), name_ptr);
    table.Unlock(entry);

    return SyscallResult::Ok(static_cast<u64>(id));
}

// Matches kernel.c sys_evf_close (541)
KernelError SysEvfClose(KThread& td, s32 id) {
    auto& table = td.td_proc->p_id_set;
    IdTableEntry* entry{};
    void* data = table.WLock(static_cast<u32>(id), EvfIdType, &entry);
    if (!data) {
        return KernelError::Srch;
    }
    if (!IdTable::IsOpened(entry)) {
        table.Unlock(entry);
        return KernelError::Perm;
    }

    auto evf = StaticRefcountCast<OrbisEvf>(entry->kobj);
    table.Free(static_cast<u32>(id), entry);
    table.Unlock(entry);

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
KernelError SysEvfWait(KThread& td, s32 id, u64 bit_pattern, u32 raw_wait_mode, u64* p_res,
                       u32* p_timeout) {
    auto& proc = *td.td_proc;
    const auto wait_mode = static_cast<EvfWaitMode>(raw_wait_mode);
    const EvfWaitMode mode_cond = wait_mode & EvfWaitMode::CondMask;
    const EvfWaitMode mode_clear = wait_mode & EvfWaitMode::ClearMask;
    if (mode_cond == EvfWaitMode::None || mode_cond == EvfWaitMode::CondMask ||
        mode_clear == EvfWaitMode::ClearMask || bit_pattern == 0) {
        return KernelError::Inval;
    }

    u32 timeout = 0;
    if (p_timeout != nullptr) {
        timeout = *p_timeout;
    }

    auto& table = proc.p_id_set;
    IdTableEntry* entry{};
    void* data = table.RLock(static_cast<u32>(id), EvfIdType, &entry);
    if (!data) {
        return KernelError::Srch;
    }

    u64 res = 0;
    const KernelError ret_w = EvfWait(proc, *static_cast<OrbisEvf*>(data), bit_pattern, wait_mode,
                                      p_res != nullptr ? &res : nullptr,
                                      p_timeout != nullptr ? &timeout : nullptr);
    table.Unlock(entry);

    if (p_res != nullptr) {
        *p_res = res;
    }
    if (p_timeout != nullptr) {
        *p_timeout = timeout;
    }
    return ret_w;
}

// Matches kernel.c sys_evf_trywait (543)
KernelError SysEvfTrywait(KThread& td, s32 id, u64 bit_pattern, u32 raw_wait_mode, u64* p_res) {
    const auto wait_mode = static_cast<EvfWaitMode>(raw_wait_mode);
    const EvfWaitMode mode_cond = wait_mode & EvfWaitMode::CondMask;
    const EvfWaitMode mode_clear = wait_mode & EvfWaitMode::ClearMask;
    if (mode_cond == EvfWaitMode::None || mode_cond == EvfWaitMode::CondMask ||
        mode_clear == EvfWaitMode::ClearMask || bit_pattern == 0) {
        return KernelError::Inval;
    }

    auto& table = td.td_proc->p_id_set;
    IdTableEntry* entry{};
    void* data = table.RLock(static_cast<u32>(id), EvfIdType, &entry);
    if (!data) {
        return KernelError::Srch;
    }

    u64 res = 0;
    const KernelError ret_w = EvfTrywait(*static_cast<OrbisEvf*>(data), bit_pattern, wait_mode,
                                         p_res != nullptr ? &res : nullptr);
    table.Unlock(entry);

    if (p_res != nullptr) {
        *p_res = res;
    }
    return ret_w;
}

// Matches kernel.c sys_evf_set (544)
KernelError SysEvfSet(KThread& td, s32 id, u64 bit_pattern) {
    auto& table = td.td_proc->p_id_set;
    IdTableEntry* entry{};
    void* data = table.RLock(static_cast<u32>(id), EvfIdType, &entry);
    if (!data) {
        return KernelError::Srch;
    }

    EvfSet(*static_cast<OrbisEvf*>(data), bit_pattern);
    table.Unlock(entry);
    return KernelError::Ok;
}

// Matches kernel.c sys_evf_clear (545)
KernelError SysEvfClear(KThread& td, s32 id, u64 bit_pattern) {
    auto& table = td.td_proc->p_id_set;
    IdTableEntry* entry{};
    void* data = table.RLock(static_cast<u32>(id), EvfIdType, &entry);
    if (!data) {
        return KernelError::Srch;
    }

    auto& evf = *static_cast<OrbisEvf*>(data);
    MtxLock(&evf.mtx);
    evf.bit_pattern &= bit_pattern;
    MtxUnlock(&evf.mtx);
    table.Unlock(entry);
    return KernelError::Ok;
}

// Matches kernel.c sys_evf_cancel (546)
KernelError SysEvfCancel(KThread& td, s32 id, u64 set_pattern, s32* p_num_wait) {
    auto& table = td.td_proc->p_id_set;
    IdTableEntry* entry{};
    void* data = table.RLock(static_cast<u32>(id), EvfIdType, &entry);
    if (!data) {
        return KernelError::Srch;
    }

    const s32 num = EvfCancel(*static_cast<OrbisEvf*>(data), set_pattern);
    table.Unlock(entry);

    if (p_num_wait != nullptr) {
        *p_num_wait = num;
    }
    return KernelError::Ok;
}

} // namespace Core
