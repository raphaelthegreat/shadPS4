// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include <algorithm>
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
#include "core/memory/orbis_sem.h"
#include "core/memory/queue.h"
#include "core/memory/refcount.h"

namespace Core {

namespace {

constexpr u16 OsemIdType = 0x120;
constexpr size_t OsemMaxNameLen = 0x20;
constexpr size_t OsemMaxIdCount = 0x4000;

constexpr u32 OsemAttrFifo = 0x1;
constexpr u32 OsemAttrPrio = 0x2;
constexpr u32 OsemAttrOpen = 0x100;
constexpr u32 OsemAttrDeleting = 0x1000;
constexpr u32 OsemAttrValidMask = OsemAttrFifo | OsemAttrPrio | OsemAttrOpen;

struct OrbisSemaWaiter : TailqEntry<OrbisSemaWaiter> {
    KThread* td{};
    s32 need_count{};
    KernelError result{KernelError::Ok};
    bool woken{false};
    bool in_queue{false};
};

struct OrbisSema : RefcountObject {
    Mtx mtx;
    Cv cv;
    Tailq<OrbisSemaWaiter> waiters;
    s32 count{};
    u32 attr{};
    s32 init_count{};
    s32 max_count{};
    s32 num_wait_threads{};
    s32 ref_count{};
    s32 creator_pid{};

    OrbisSema() {
        MtxInit(&mtx, "osem");
        CvInit(&cv, "osem");
    }

    ~OrbisSema() override {
        CvDestroy(&cv);
        MtxDestroy(&mtx);
    }
};

// Matches kernel.c orbis_gnt.c global name table for OsemIdType (0x120).
struct OsemGnt {
    std::mutex mtx;
    std::unordered_map<std::string, RefcountPtr<OrbisSema>> entries;
};

OsemGnt& GetOsemGnt() {
    static OsemGnt gnt;
    return gnt;
}

s32 IdAllocAndSet(NamedObjTable& table, std::string name, RefcountPtr<OrbisSema> sem,
                  bool opened) {
    std::scoped_lock lk{table.mutex};
    for (size_t i = 0; i < table.entries.size(); ++i) {
        if (!table.entries[i].in_use) {
            table.entries[i] = NamedObjEntry{
                .name = std::move(name),
                .obj = sem.get(),
                .kobj = std::move(sem),
                .type = OsemIdType,
                .opened = opened,
                .in_use = true,
            };
            return static_cast<s32>(i + 1);
        }
    }
    if (table.entries.size() >= OsemMaxIdCount) {
        return -1;
    }
    table.entries.push_back(NamedObjEntry{
        .name = std::move(name),
        .obj = sem.get(),
        .kobj = std::move(sem),
        .type = OsemIdType,
        .opened = opened,
        .in_use = true,
    });
    return static_cast<s32>(table.entries.size());
}

RefcountPtr<OrbisSema> IdLookup(NamedObjTable& table, s32 id, bool* out_opened = nullptr) {
    std::scoped_lock lk{table.mutex};
    if (id <= 0 || static_cast<size_t>(id) > table.entries.size()) {
        return nullptr;
    }
    const auto& entry = table.entries[static_cast<size_t>(id - 1)];
    if (!entry.in_use || entry.type != OsemIdType) {
        return nullptr;
    }
    if (out_opened) {
        *out_opened = entry.opened;
    }
    return StaticRefcountCast<OrbisSema>(entry.kobj);
}

// Matches kernel.c osem_wait (0xffffffff8225feb0)
KernelError OsemWait(Proc& proc, OrbisSema& sem, s32 need_count, u32* p_timeout) {
    MtxLock(&sem.mtx);

    if ((sem.attr & OsemAttrDeleting) != 0) {
        MtxUnlock(&sem.mtx);
        return KernelError::Acces;
    }
    if (need_count <= sem.count) {
        sem.count -= need_count;
        MtxUnlock(&sem.mtx);
        return KernelError::Ok;
    }
    if (sem.max_count < need_count) {
        MtxUnlock(&sem.mtx);
        return KernelError::Inval;
    }

    KThread& td = CurThread(proc);
    OrbisSemaWaiter waiter{};
    waiter.td = &td;
    waiter.need_count = need_count;
    waiter.in_queue = true;

    if ((sem.attr & OsemAttrFifo) == 0 && !sem.waiters.empty()) {
        bool inserted = false;
        for (auto& node : sem.waiters) {
            if (td.td_base_user_pri < node.td->td_base_user_pri) {
                sem.waiters.insert_before(node, waiter);
                inserted = true;
                break;
            }
        }
        if (!inserted) {
            sem.waiters.push_back(waiter);
        }
    } else {
        sem.waiters.push_back(waiter);
    }
    ++sem.num_wait_threads;

    KernelError err = KernelError::Ok;
    if (p_timeout != nullptr) {
        using Clock = std::chrono::steady_clock;
        u64 remaining_ns = static_cast<u64>(*p_timeout) * 1000ULL;

        for (;;) {
            const KernelTimeval tv{
                .tv_sec = static_cast<s64>(remaining_ns / 1'000'000'000ULL),
                .tv_usec = static_cast<s64>((remaining_ns % 1'000'000'000ULL) / 1000ULL),
            };
            const auto t_start = Clock::now();
            const KernelError ret = CvTimedwaitSigProctime(&sem.cv, &sem.mtx, TvToHz(&tv));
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
            err = CvWaitSig(&sem.cv, &sem.mtx);
            if (err != KernelError::Ok) {
                break;
            }
        }
    }

    KernelError out_err = KernelError::Ok;
    if (err != KernelError::Ok && !waiter.woken) {
        if (waiter.in_queue) {
            sem.waiters.remove(waiter);
            waiter.in_queue = false;
        }
        if (err == KernelError::WouldBlock) {
            err = KernelError::TimedOut;
            if (p_timeout != nullptr) {
                *p_timeout = 0;
            }
        }
        out_err = err;
    }

    --sem.num_wait_threads;
    if (sem.num_wait_threads == 0 && (sem.attr & OsemAttrDeleting) != 0) {
        CvSignal(&sem.cv);
    }

    MtxUnlock(&sem.mtx);

    if (out_err == KernelError::Ok) {
        out_err = waiter.result;
    }
    return out_err;
}

// Matches kernel.c osem_post (0xffffffff82260360)
KernelError OsemPost(OrbisSema& sem, s32 signal_count) {
    MtxLock(&sem.mtx);

    if ((sem.attr & OsemAttrDeleting) != 0) {
        MtxUnlock(&sem.mtx);
        return KernelError::Ok;
    }

    const s64 sum = static_cast<s64>(sem.count) + static_cast<s64>(signal_count);
    if (sum < 0 || sum > sem.max_count) {
        MtxUnlock(&sem.mtx);
        return KernelError::Inval;
    }
    sem.count = static_cast<s32>(sum);

    while (!sem.waiters.empty() && sem.count > 0) {
        OrbisSemaWaiter* w = sem.waiters.front();
        if (sem.count < w->need_count) {
            break;
        }
        sem.count -= w->need_count;
        sem.waiters.pop_front();
        w->in_queue = false;
        w->woken = true;
        CvSignalTo(&sem.cv, w->td);
    }

    MtxUnlock(&sem.mtx);
    return KernelError::Ok;
}

// Matches kernel.c osem_cancel (0xffffffff82260520)
KernelError OsemCancel(OrbisSema& sem, s32 set_count, s32* out_num_waiters) {
    MtxLock(&sem.mtx);

    if ((sem.attr & OsemAttrDeleting) != 0) {
        *out_num_waiters = 0;
        MtxUnlock(&sem.mtx);
        return KernelError::Ok;
    }
    if (sem.max_count < set_count) {
        MtxUnlock(&sem.mtx);
        return KernelError::Inval;
    }
    if (set_count < 0) {
        set_count = sem.init_count;
    }
    sem.count = set_count;
    *out_num_waiters = sem.num_wait_threads;

    while (OrbisSemaWaiter* w = sem.waiters.pop_front()) {
        w->in_queue = false;
        w->result = KernelError::Canceled;
        w->woken = true;
        CvSignalTo(&sem.cv, w->td);
    }

    MtxUnlock(&sem.mtx);
    return KernelError::Ok;
}

// Matches kernel.c osem_delete (0xffffffff82260670)
void OsemDelete(OrbisSema& sem) {
    MtxLock(&sem.mtx);

    if ((sem.attr & OsemAttrDeleting) == 0) {
        sem.attr |= OsemAttrDeleting;
        while (OrbisSemaWaiter* w = sem.waiters.pop_front()) {
            w->in_queue = false;
            w->result = KernelError::Acces;
            w->woken = true;
            CvSignalTo(&sem.cv, w->td);
        }
        while (sem.num_wait_threads != 0) {
            CvWait(&sem.cv, &sem.mtx);
        }
    }

    MtxUnlock(&sem.mtx);
}

} // namespace

// Matches kernel.c sys_osem_create (0xffffffff82260850)
SyscallResult SysOsemCreate(KThread& td, const char* name, u32 attr, s32 init_count, s32 max_count) {
    auto& proc = *td.td_proc;
    if ((attr & ~OsemAttrValidMask) != 0 || (attr & (OsemAttrFifo | OsemAttrPrio)) == (OsemAttrFifo | OsemAttrPrio)) {
        return SyscallResult::Err(KernelError::Inval);
    }
    if ((attr & (OsemAttrFifo | OsemAttrPrio)) == 0) {
        attr |= OsemAttrFifo;
    }
    if (init_count < 0 || max_count <= 0 || init_count > max_count || name == nullptr) {
        return SyscallResult::Err(KernelError::Inval);
    }

    const size_t len = strnlen(name, OsemMaxNameLen);
    if (len >= OsemMaxNameLen) {
        return SyscallResult::Err(KernelError::NameTooLong);
    }
    std::string kname(name, len);

    auto sem = MakeRefcount<OrbisSema>();
    sem->count = init_count;
    sem->init_count = init_count;
    sem->max_count = max_count;
    sem->attr = attr;
    sem->creator_pid = proc.p_pid;

    if ((attr & OsemAttrOpen) != 0) {
        auto& gnt = GetOsemGnt();
        std::scoped_lock lk{gnt.mtx};
        if (gnt.entries.contains(kname)) {
            return SyscallResult::Err(KernelError::Perm);
        }
        sem->ref_count = 1;
        gnt.entries.emplace(kname, sem);
    }

    const s32 id = IdAllocAndSet(proc.p_id_set, kname, sem, false);
    if (id == -1) {
        if ((attr & OsemAttrOpen) != 0) {
            auto& gnt = GetOsemGnt();
            std::scoped_lock lk{gnt.mtx};
            gnt.entries.erase(kname);
        }
        return SyscallResult::Err(KernelError::Again);
    }

    return SyscallResult::Ok(static_cast<u64>(id));
}

// Matches kernel.c sys_osem_delete (0xffffffff82260a90)
KernelError SysOsemDelete(KThread& td, s32 id) {
    auto& proc = *td.td_proc;
    bool opened = false;
    auto sem = IdLookup(proc.p_id_set, id, &opened);
    if (!sem) {
        return KernelError::Srch;
    }
    if (opened) {
        return KernelError::Perm;
    }

    OsemDelete(*sem);

    std::string kname;
    bool removed = false;
    {
        auto& table = proc.p_id_set;
        std::scoped_lock lk{table.mutex};
        if (id > 0 && static_cast<size_t>(id) <= table.entries.size()) {
            auto& entry = table.entries[static_cast<size_t>(id - 1)];
            if (entry.in_use && entry.type == OsemIdType && entry.kobj == sem) {
                kname = std::move(entry.name);
                entry = {};
                removed = true;
            }
        }
    }

    if (removed && (sem->attr & OsemAttrOpen) != 0) {
        auto& gnt = GetOsemGnt();
        std::scoped_lock lk{gnt.mtx};
        auto it = gnt.entries.find(kname);
        if (it != gnt.entries.end() && it->second == sem) {
            gnt.entries.erase(it);
        }
        --sem->ref_count;
    }

    return KernelError::Ok;
}

// Matches kernel.c sys_osem_open (0xffffffff82260e50)
SyscallResult SysOsemOpen(KThread& td, const char* name) {
    auto& proc = *td.td_proc;
    if (name == nullptr) {
        return SyscallResult::Err(KernelError::Fault);
    }

    const size_t len = strnlen(name, OsemMaxNameLen);
    if (len >= OsemMaxNameLen) {
        return SyscallResult::Err(KernelError::NameTooLong);
    }
    std::string kname(name, len);

    RefcountPtr<OrbisSema> sem;
    {
        auto& gnt = GetOsemGnt();
        std::scoped_lock lk{gnt.mtx};
        auto it = gnt.entries.find(kname);
        if (it == gnt.entries.end()) {
            return SyscallResult::Err(KernelError::Srch);
        }
        sem = it->second;
        ++sem->ref_count;
    }

    const s32 id = IdAllocAndSet(proc.p_id_set, std::move(kname), sem, true);
    if (id == -1) {
        auto& gnt = GetOsemGnt();
        std::scoped_lock lk{gnt.mtx};
        --sem->ref_count;
        return SyscallResult::Err(KernelError::Again);
    }

    return SyscallResult::Ok(static_cast<u64>(id));
}

// Matches kernel.c sys_osem_close (0xffffffff82261010)
KernelError SysOsemClose(KThread& td, s32 id) {
    auto& proc = *td.td_proc;
    RefcountPtr<OrbisSema> sem;
    {
        auto& table = proc.p_id_set;
        std::scoped_lock lk{table.mutex};
        if (id <= 0 || static_cast<size_t>(id) > table.entries.size()) {
            return KernelError::Srch;
        }
        auto& entry = table.entries[static_cast<size_t>(id - 1)];
        if (!entry.in_use || entry.type != OsemIdType) {
            return KernelError::Srch;
        }
        if (!entry.opened) {
            return KernelError::Perm;
        }
        sem = StaticRefcountCast<OrbisSema>(entry.kobj);
        entry = {};
    }

    bool should_delete = false;
    {
        auto& gnt = GetOsemGnt();
        std::scoped_lock lk{gnt.mtx};
        --sem->ref_count;
        should_delete = (sem->ref_count == 0);
    }
    if (should_delete) {
        OsemDelete(*sem);
    }

    return KernelError::Ok;
}

// Matches kernel.c sys_osem_wait (0xffffffff82260bd0)
KernelError SysOsemWait(KThread& td, s32 id, s32 need_count, u32* p_timeout) {
    auto& proc = *td.td_proc;
    if (need_count < 1) {
        return KernelError::Inval;
    }

    u32 timeout = 0;
    if (p_timeout != nullptr) {
        timeout = *p_timeout;
    }

    auto sem = IdLookup(proc.p_id_set, id);
    if (!sem) {
        return KernelError::Srch;
    }

    const KernelError err = OsemWait(proc, *sem, need_count, p_timeout != nullptr ? &timeout : nullptr);
    if (p_timeout != nullptr) {
        *p_timeout = timeout;
    }
    return err;
}

// Matches kernel.c sys_osem_trywait (0xffffffff82260ce0)
KernelError SysOsemTrywait(KThread& td, s32 id, s32 need_count) {
    auto& proc = *td.td_proc;
    if (need_count < 1) {
        return KernelError::Inval;
    }

    auto sem = IdLookup(proc.p_id_set, id);
    if (!sem) {
        return KernelError::Srch;
    }

    MtxLock(&sem->mtx);
    KernelError err = KernelError::Busy;
    if (sem->count >= need_count) {
        sem->count -= need_count;
        err = KernelError::Ok;
    } else if (sem->max_count < need_count) {
        err = KernelError::Inval;
    }
    MtxUnlock(&sem->mtx);
    return err;
}

// Matches kernel.c sys_osem_post (0xffffffff82260d50)
KernelError SysOsemPost(KThread& td, s32 id, s32 signal_count) {
    auto& proc = *td.td_proc;
    if (signal_count < 1) {
        return KernelError::Inval;
    }

    auto sem = IdLookup(proc.p_id_set, id);
    if (!sem) {
        return KernelError::Srch;
    }

    return OsemPost(*sem, signal_count);
}

// Matches kernel.c sys_osem_cancel (0xffffffff82260dc0)
KernelError SysOsemCancel(KThread& td, s32 id, s32 set_count, s32* p_num_wait_threads) {
    auto& proc = *td.td_proc;
    auto sem = IdLookup(proc.p_id_set, id);
    if (!sem) {
        return KernelError::Srch;
    }

    s32 num_waiters = 0;
    const KernelError err = OsemCancel(*sem, set_count, &num_waiters);
    if (err == KernelError::Ok && p_num_wait_threads != nullptr) {
        *p_num_wait_threads = num_waiters;
    }
    return err;
}

} // namespace Core
