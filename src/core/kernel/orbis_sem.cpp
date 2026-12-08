// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include <algorithm>
#include <cstring>
#include <mutex>
#include <string>
#include <unordered_map>

#include "common/enum.h"
#include "core/kernel/condvar.h"
#include "core/kernel/proc.h"
#include "core/kernel/mutex.h"
#include "core/kernel/orbis_idt.h"
#include "core/kernel/orbis_sem.h"
#include "core/kernel/queue.h"
#include "core/kernel/refcount.h"
#include "core/kernel/thr.h"
#include "core/kernel/time.h"

namespace Core {

namespace {

constexpr IdObjType OsemIdType = static_cast<IdObjType>(0x120);
constexpr size_t OsemMaxNameLen = 0x20;

enum class OsemAttr : u32 {
    None = 0,
    Fifo = 0x1,
    Prio = 0x2,
    Open = 0x100,
    Deleting = 0x1000,
    QueueMask = Fifo | Prio,
    ValidMask = Fifo | Prio | Open,
};
DECLARE_ENUM_FLAG_OPERATORS(OsemAttr)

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
    std::string name;
    s32 count{};
    OsemAttr attr{OsemAttr::None};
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

struct OsemGnt {
    std::mutex mtx;
    std::unordered_map<std::string, RefcountPtr<OrbisSema>> entries;
};

OsemGnt& GetOsemGnt() {
    static OsemGnt gnt;
    return gnt;
}

// Matches kernel.c osem_wait (0xffffffff8225feb0)
KernelError OsemWait(Proc& proc, OrbisSema& sem, s32 need_count, u32* p_timeout) {
    MtxLock(&sem.mtx);

    if (True(sem.attr & OsemAttr::Deleting)) {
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

    if (False(sem.attr & OsemAttr::Fifo) && !sem.waiters.empty()) {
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
            const KernelError ret = CvTimedwaitSigProctime(&sem.cv, &sem.mtx, TvToHz(&tv));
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
    if (sem.num_wait_threads == 0 && True(sem.attr & OsemAttr::Deleting)) {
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

    if (True(sem.attr & OsemAttr::Deleting)) {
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

    if (True(sem.attr & OsemAttr::Deleting)) {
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
    }
    CvBroadcastPri(&sem.cv, 0);

    MtxUnlock(&sem.mtx);
    return KernelError::Ok;
}

// Matches kernel.c osem_delete (0xffffffff82260670)
void OsemDelete(OrbisSema& sem) {
    MtxLock(&sem.mtx);

    if (False(sem.attr & OsemAttr::Deleting)) {
        sem.attr |= OsemAttr::Deleting;
        while (OrbisSemaWaiter* w = sem.waiters.pop_front()) {
            w->in_queue = false;
            w->result = KernelError::Acces;
            w->woken = true;
        }
        CvBroadcastPri(&sem.cv, 0);
        while (sem.num_wait_threads != 0) {
            CvWaitSig(&sem.cv, &sem.mtx);
        }
    }

    MtxUnlock(&sem.mtx);
}

} // namespace

// Matches kernel.c sys_osem_create (0xffffffff82260850)
SyscallResult SysOsemCreate(KThread& td, const char* name, u32 raw_attr, s32 init_count,
                            s32 max_count) {
    auto& proc = *td.td_proc;
    auto attr = static_cast<OsemAttr>(raw_attr);
    if (True(attr & ~OsemAttr::ValidMask) || (attr & OsemAttr::QueueMask) == OsemAttr::QueueMask) {
        return SyscallResult::Err(KernelError::Inval);
    }
    if (False(attr & OsemAttr::QueueMask)) {
        attr |= OsemAttr::Fifo;
    }
    if (init_count < 0 || max_count <= 0 || init_count > max_count || name == nullptr) {
        return SyscallResult::Err(KernelError::Inval);
    }

    const size_t len = strnlen(name, OsemMaxNameLen);
    if (len >= OsemMaxNameLen) {
        return SyscallResult::Err(KernelError::NameTooLong);
    }

    auto sem = MakeRefcount<OrbisSema>();
    sem->name.assign(name, len);
    sem->count = init_count;
    sem->init_count = init_count;
    sem->max_count = max_count;
    sem->attr = attr;

    auto& table = proc.p_id_set;
    IdTableEntry* entry{};
    const s32 id = table.Alloc(&entry);
    if (id < 0) {
        return SyscallResult::Err(KernelError::Again);
    }

    if (True(attr & OsemAttr::Open)) {
        sem->ref_count = 1;
        auto& gnt = GetOsemGnt();
        std::scoped_lock lk{gnt.mtx};
        if (gnt.entries.contains(sem->name)) {
            table.Free(static_cast<u32>(id), entry);
            table.Unlock(entry);
            return SyscallResult::Err(KernelError::Perm);
        }
        gnt.entries.emplace(sem->name, sem);
    } else {
        sem->ref_count = 0;
    }

    sem->creator_pid = proc.p_pid;
    const char* name_ptr = sem->name.c_str();
    table.Set(entry, OsemIdType, std::move(sem), name_ptr);
    table.Unlock(entry);

    return SyscallResult::Ok(static_cast<u64>(id));
}

// Matches kernel.c sys_osem_delete (0xffffffff82260a90)
KernelError SysOsemDelete(KThread& td, s32 id) {
    auto& table = td.td_proc->p_id_set;
    IdTableEntry* entry{};
    void* data = table.RLock(static_cast<u32>(id), OsemIdType, &entry);
    if (!data) {
        return KernelError::Srch;
    }
    if (IdTable::IsOpened(entry)) {
        table.Unlock(entry);
        return KernelError::Perm;
    }

    OsemDelete(*static_cast<OrbisSema*>(data));
    table.Unlock(entry);

    data = table.WLock(static_cast<u32>(id), OsemIdType, &entry);
    if (data != nullptr) {
        auto sem = StaticRefcountCast<OrbisSema>(entry->kobj);
        table.Free(static_cast<u32>(id), entry);
        table.Unlock(entry);

        if (True(sem->attr & OsemAttr::Open)) {
            auto& gnt = GetOsemGnt();
            std::scoped_lock lk{gnt.mtx};
            auto it = gnt.entries.find(sem->name);
            if (it != gnt.entries.end() && it->second == sem) {
                gnt.entries.erase(it);
            }
            --sem->ref_count;
        }
    }

    return KernelError::Ok;
}

// Matches kernel.c sys_osem_open (0xffffffff82260e50)
SyscallResult SysOsemOpen(KThread& td, const char* name) {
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

    auto& table = td.td_proc->p_id_set;
    IdTableEntry* entry{};
    const s32 id = table.Alloc(&entry);
    if (id < 0) {
        auto& gnt = GetOsemGnt();
        std::scoped_lock lk{gnt.mtx};
        --sem->ref_count;
        return SyscallResult::Err(KernelError::Again);
    }

    const char* name_ptr = sem->name.c_str();
    table.SetOpen(entry, OsemIdType, std::move(sem), name_ptr);
    table.Unlock(entry);

    return SyscallResult::Ok(static_cast<u64>(id));
}

// Matches kernel.c sys_osem_close (0xffffffff82261010)
KernelError SysOsemClose(KThread& td, s32 id) {
    auto& table = td.td_proc->p_id_set;
    IdTableEntry* entry{};
    void* data = table.WLock(static_cast<u32>(id), OsemIdType, &entry);
    if (!data) {
        return KernelError::Srch;
    }
    if (!IdTable::IsOpened(entry)) {
        table.Unlock(entry);
        return KernelError::Perm;
    }

    auto sem = StaticRefcountCast<OrbisSema>(entry->kobj);
    table.Free(static_cast<u32>(id), entry);
    table.Unlock(entry);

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

    auto& table = proc.p_id_set;
    IdTableEntry* entry{};
    void* data = table.RLock(static_cast<u32>(id), OsemIdType, &entry);
    if (!data) {
        return KernelError::Srch;
    }

    const KernelError err =
        OsemWait(proc, *static_cast<OrbisSema*>(data), need_count, p_timeout ? &timeout : nullptr);
    table.Unlock(entry);

    if (p_timeout != nullptr) {
        *p_timeout = timeout;
    }
    return err;
}

// Matches kernel.c sys_osem_trywait (0xffffffff82260ce0)
KernelError SysOsemTrywait(KThread& td, s32 id, s32 need_count) {
    if (need_count < 1) {
        return KernelError::Inval;
    }

    auto& table = td.td_proc->p_id_set;
    IdTableEntry* entry{};
    void* data = table.RLock(static_cast<u32>(id), OsemIdType, &entry);
    if (!data) {
        return KernelError::Srch;
    }

    auto* sem = static_cast<OrbisSema*>(data);
    MtxLock(&sem->mtx);
    KernelError err = KernelError::Busy;
    if (sem->count >= need_count) {
        sem->count -= need_count;
        err = KernelError::Ok;
    } else if (sem->max_count < need_count) {
        err = KernelError::Inval;
    }
    MtxUnlock(&sem->mtx);
    table.Unlock(entry);
    return err;
}

// Matches kernel.c sys_osem_post (0xffffffff82260d50)
KernelError SysOsemPost(KThread& td, s32 id, s32 signal_count) {
    if (signal_count < 1) {
        return KernelError::Inval;
    }

    auto& table = td.td_proc->p_id_set;
    IdTableEntry* entry{};
    void* data = table.RLock(static_cast<u32>(id), OsemIdType, &entry);
    if (!data) {
        return KernelError::Srch;
    }

    const KernelError err = OsemPost(*static_cast<OrbisSema*>(data), signal_count);
    table.Unlock(entry);
    return err;
}

// Matches kernel.c sys_osem_cancel (0xffffffff82260dc0)
KernelError SysOsemCancel(KThread& td, s32 id, s32 set_count, s32* p_num_wait_threads) {
    auto& table = td.td_proc->p_id_set;
    IdTableEntry* entry{};
    void* data = table.RLock(static_cast<u32>(id), OsemIdType, &entry);
    if (!data) {
        return KernelError::Srch;
    }

    s32 num_waiters = 0;
    const KernelError err = OsemCancel(*static_cast<OrbisSema*>(data), set_count, &num_waiters);
    table.Unlock(entry);

    if (err == KernelError::Ok && p_num_wait_threads != nullptr) {
        *p_num_wait_threads = num_waiters;
    }
    return err;
}

} // namespace Core
