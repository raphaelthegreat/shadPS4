// SPDX-FileCopyrightText: Copyright 2025-2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include <atomic>

#include <cctype>
#include <cstddef>
#include <cstring>
#include <fmt/format.h>
#include "common/logging/log.h"
#include "core/libraries/error_codes.h"
#include "core/libraries/kernel/kernel.h"
#include "core/libraries/kernel/process.h"
#include "core/libraries/kernel/threads.h"
#include "core/libraries/kernel/threads/pthread.h"
#include "core/libraries/kernel/time.h"
#include "core/libraries/libs.h"
#include "core/libraries/np/np_common.h"
#include "core/libraries/np/np_error.h"
#include "core/libraries/np/np_types.h"
#include "core/memory/dynlib.h"

namespace Libraries::Np::NpCommon {

struct LibkernelImports {
    Hle::Import::Func<&Kernel::posix_pthread_attr_destroy, "zHchY8ft5pk">
        posix_pthread_attr_destroy;
    Hle::Import::Func<&Kernel::posix_pthread_attr_init, "wtkt-teR1so"> posix_pthread_attr_init;
    Hle::Import::Func<&Kernel::posix_pthread_attr_setinheritsched, "7ZlAakEf0Qg">
        posix_pthread_attr_setinheritsched;
    Hle::Import::Func<&Kernel::posix_pthread_attr_setschedparam, "euKRgm0Vn2M">
        posix_pthread_attr_setschedparam;
    Hle::Import::Func<&Kernel::posix_pthread_attr_setschedpolicy, "JarMIy8kKEY">
        posix_pthread_attr_setschedpolicy;
    Hle::Import::Func<&Kernel::posix_pthread_attr_setstacksize, "2Q0z6rnBrTE">
        posix_pthread_attr_setstacksize;
    Hle::Import::Func<&Kernel::posix_pthread_cond_destroy, "RXXqi4CtF8w">
        posix_pthread_cond_destroy;
    Hle::Import::Func<&Kernel::posix_pthread_cond_reltimedwait_np, "K953PF5u6Pc">
        posix_pthread_cond_reltimedwait_np;
    Hle::Import::Func<&Kernel::posix_pthread_cond_signal, "2MOy+rUfuhQ"> posix_pthread_cond_signal;
    Hle::Import::Func<&Kernel::posix_pthread_cond_wait, "Op8TBGY5KHg"> posix_pthread_cond_wait;
    Hle::Import::Func<&Kernel::posix_pthread_condattr_destroy, "dJcuQVn6-Iw">
        posix_pthread_condattr_destroy;
    Hle::Import::Func<&Kernel::posix_pthread_condattr_init, "mKoTx03HRWA">
        posix_pthread_condattr_init;
    Hle::Import::Func<&Kernel::posix_pthread_create_name_np, "Jmi+9w9u0E4">
        posix_pthread_create_name_np;
    Hle::Import::Func<&Kernel::posix_pthread_join, "h9CcP3J0oVM"> posix_pthread_join;
    Hle::Import::Func<&Kernel::posix_pthread_mutex_destroy, "ltCfaGr2JGE">
        posix_pthread_mutex_destroy;
    Hle::Import::Func<&Kernel::posix_pthread_mutex_lock, "7H0iTOciTLo"> posix_pthread_mutex_lock;
    Hle::Import::Func<&Kernel::posix_pthread_mutex_trylock, "K-jXhbt2gn4">
        posix_pthread_mutex_trylock;
    Hle::Import::Func<&Kernel::posix_pthread_mutex_unlock, "2Z+PpY6CaJg">
        posix_pthread_mutex_unlock;
    Hle::Import::Func<&Kernel::posix_pthread_mutexattr_destroy, "HF7lK46xzjY">
        posix_pthread_mutexattr_destroy;
    Hle::Import::Func<&Kernel::posix_pthread_mutexattr_init, "dQHWEsJtoE4">
        posix_pthread_mutexattr_init;
    Hle::Import::Func<&Kernel::posix_pthread_mutexattr_settype, "mDmgMOGVUqg">
        posix_pthread_mutexattr_settype;
    Hle::Import::Func<&Kernel::sceKernelClockGettime, "QBi7HCK03hw"> sceKernelClockGettime;
    Hle::Import::Func<&Kernel::sceKernelGetCompiledSdkVersion, "WB66evu8bsU">
        sceKernelGetCompiledSdkVersion;
    Hle::Import::Func<&Kernel::sceKernelGetSystemSwVersion, "Mv1zUObHvXI">
        sceKernelGetSystemSwVersion;
    Hle::Import::Func<&Kernel::scePthreadAttrSetaffinity, "3qxgM4ezETA"> scePthreadAttrSetaffinity;
    Hle::Import::Func<&Kernel::scePthreadCondInit, "2Tb92quprl0"> scePthreadCondInit;
    Hle::Import::Func<&Kernel::scePthreadMutexInit, "cmo1RIYva9o"> scePthreadMutexInit;
};

static const LibkernelImports* g_libkernel{};
static std::atomic<const LibkernelImports*> g_bound_libkernel{};

static const LibkernelImports* Libkernel() {
    if (const auto* imports = g_bound_libkernel.load(std::memory_order_acquire)) {
        return imports;
    }
    auto& process = Core::CurProc();
    const auto* definition = process.hle_modules.FindModule("libSceNpCommon");
    ASSERT(definition && g_libkernel);
    ASSERT(process.p_dynlib.BindHleModuleImports(*definition) == Core::KernelError::Ok);
    g_bound_libkernel.store(g_libkernel, std::memory_order_release);
    return g_libkernel;
}

namespace {
static_assert(sizeof(OrbisNpCalloutEntry) == 0x20);
static_assert(offsetof(OrbisNpCalloutContext, thread) == 0x00);
static_assert(offsetof(OrbisNpCalloutContext, mutex) == 0x08);
static_assert(offsetof(OrbisNpCalloutContext, cond) == 0x10);
static_assert(offsetof(OrbisNpCalloutContext, active) == 0x18);
static_assert(offsetof(OrbisNpCalloutContext, stop_requested) == 0x1c);
static_assert(offsetof(OrbisNpCalloutContext, head) == 0x20);
static_assert(sizeof(OrbisNpCalloutContext) == 0x28);

s32 NormalizeNpCommonResult(int rc) {
    if (rc <= 0) {
        return rc;
    }
    return Libraries::Kernel::ErrnoToSceKernelError(rc);
}

u32 NormalizeNpTryLockResult(int rc) {
    const s32 sce_rc = NormalizeNpCommonResult(rc);
    if (sce_rc == ORBIS_KERNEL_ERROR_EBUSY) {
        return ORBIS_NP_LW_MUTEX_ERROR_BUSY;
    }
    return static_cast<u32>(sce_rc);
}

void* PS4_SYSV_ABI NpCalloutThreadMain(void* arg) {
    auto* ctx = static_cast<OrbisNpCalloutContext*>(arg);
    const auto mutex = &ctx->mutex;
    sceNpMutexLock(mutex);

    for (;;) {
        s64 now_usec = 0;
        sceNpGetSystemClockUsec(&now_usec);

        auto* entry = ctx->head;
        u32 wait_usec = 0;

        if (entry == nullptr) {
            if (ctx->stop_requested > 0) {
                break;
            }
        } else {
            const u64 deadline = static_cast<u64>(entry->deadline_usec);
            const u64 now = static_cast<u64>(now_usec);
            const u64 remaining = deadline - now;
            if (deadline < now || remaining == 0) {
                ctx->head = entry->next;
                sceNpMutexUnlock(mutex);
                if (entry->handler != nullptr) {
                    entry->handler(entry->arg);
                }
                sceNpMutexLock(mutex);
                continue;
            }

            if (ctx->stop_requested > 0) {
                break;
            }

            wait_usec = static_cast<u32>(remaining > 0xffffffffULL ? 0xffffffffULL : remaining);
        }

        sceNpCondTimedwait(&ctx->cond, mutex, wait_usec);
        if (ctx->stop_requested > 0) {
            break;
        }
    }

    sceNpMutexUnlock(mutex);
    return nullptr;
}
} // namespace

s32 PS4_SYSV_ABI sceNpCmpNpId(OrbisNpId* np_id1, OrbisNpId* np_id2) {
    if (np_id1 == nullptr || np_id2 == nullptr) {
        return ORBIS_NP_ERROR_INVALID_ARGUMENT;
    }

    if (std::strncmp(np_id1->handle.data, np_id2->handle.data, ORBIS_NP_ONLINEID_MAX_LENGTH) != 0) {
        return ORBIS_NP_UTIL_ERROR_NOT_MATCH;
    }

    for (u32 i = 0; i < 8; i++) {
        if (np_id1->opt[i] != np_id2->opt[i]) {
            return ORBIS_NP_UTIL_ERROR_NOT_MATCH;
        }
    }

    for (u32 i = 0; i < 8; i++) {
        if (np_id1->reserved[i] != np_id2->reserved[i]) {
            return ORBIS_NP_UTIL_ERROR_NOT_MATCH;
        }
    }

    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpCmpNpIdInOrder(OrbisNpId* np_id1, OrbisNpId* np_id2, u32* out_result) {
    if (np_id1 == nullptr || np_id2 == nullptr || out_result == nullptr) {
        return ORBIS_NP_ERROR_INVALID_ARGUMENT;
    }

    s32 compare =
        std::strncmp(np_id1->handle.data, np_id2->handle.data, ORBIS_NP_ONLINEID_MAX_LENGTH);
    if (compare < 0) {
        *out_result = -1;
        return ORBIS_OK;
    } else if (compare > 0) {
        *out_result = 1;
        return ORBIS_OK;
    }

    for (u32 i = 0; i < 8; i++) {
        if (np_id1->opt[i] < np_id2->opt[i]) {
            *out_result = -1;
            return ORBIS_OK;
        } else if (np_id1->opt[i] > np_id2->opt[i]) {
            *out_result = 1;
            return ORBIS_OK;
        }
    }

    for (u32 i = 0; i < 8; i++) {
        if (np_id1->reserved[i] < np_id2->reserved[i]) {
            *out_result = -1;
            return ORBIS_OK;
        } else if (np_id1->reserved[i] > np_id2->reserved[i]) {
            *out_result = 1;
            return ORBIS_OK;
        }
    }

    *out_result = 0;
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpCmpOnlineId(OrbisNpOnlineId* online_id1, OrbisNpOnlineId* online_id2) {
    if (online_id1 == nullptr || online_id2 == nullptr) {
        return ORBIS_NP_ERROR_INVALID_ARGUMENT;
    }

    if (std::strncmp(online_id1->data, online_id2->data, ORBIS_NP_ONLINEID_MAX_LENGTH) != 0) {
        return ORBIS_NP_UTIL_ERROR_NOT_MATCH;
    }
    return ORBIS_OK;
}

u32 PS4_SYSV_ABI sceNpMutexLock(Libraries::Kernel::PthreadMutexT* mutex) {
    LOG_TRACE(Lib_NpCommon, "mutex={:p}", fmt::ptr(mutex));
    return static_cast<u32>(NormalizeNpCommonResult(Libkernel()->posix_pthread_mutex_lock(mutex)));
}

u32 PS4_SYSV_ABI sceNpMutexUnlock(Libraries::Kernel::PthreadMutexT* mutex) {
    LOG_TRACE(Lib_NpCommon, "mutex={:p}", fmt::ptr(mutex));
    return static_cast<u32>(
        NormalizeNpCommonResult(Libkernel()->posix_pthread_mutex_unlock(mutex)));
}

u32 PS4_SYSV_ABI sceNpMutexInit(Libraries::Kernel::PthreadMutexT* mutex, const char* name,
                                u64 flags) {
    LOG_DEBUG(Lib_NpCommon, "mutex={:p} name={:p} flags={:#x}", fmt::ptr(mutex), fmt::ptr(name),
              flags);

    Libraries::Kernel::PthreadMutexAttrT attr = nullptr;
    int rc = Libkernel()->posix_pthread_mutexattr_init(&attr);
    if (rc == 0) {
        if ((flags & 1) != 0) {
            rc = Libkernel()->posix_pthread_mutexattr_settype(
                &attr, Libraries::Kernel::PthreadMutexType::Recursive);
        }
        if (rc == 0) {
            rc = Libkernel()->scePthreadMutexInit(mutex, &attr, name);
        }
        Libkernel()->posix_pthread_mutexattr_destroy(&attr);
    }
    return static_cast<u32>(NormalizeNpCommonResult(rc));
}

s32 PS4_SYSV_ABI sceNpMutexDestroy(Libraries::Kernel::PthreadMutexT* mutex) {
    LOG_DEBUG(Lib_NpCommon, "mutex={:p}", fmt::ptr(mutex));
    return NormalizeNpCommonResult(Libkernel()->posix_pthread_mutex_destroy(mutex));
}

u32 PS4_SYSV_ABI sceNpMutexTryLock(Libraries::Kernel::PthreadMutexT* mutex) {
    LOG_TRACE(Lib_NpCommon, "mutex={:p}", fmt::ptr(mutex));
    return NormalizeNpTryLockResult(Libkernel()->posix_pthread_mutex_trylock(mutex));
}

u32 PS4_SYSV_ABI sceNpLwMutexLock(Libraries::Kernel::PthreadMutexT* mutex) {
    LOG_TRACE(Lib_NpCommon, "mutex={:p}", fmt::ptr(mutex));
    return sceNpMutexLock(mutex);
}

u32 PS4_SYSV_ABI sceNpLwMutexUnlock(Libraries::Kernel::PthreadMutexT* mutex) {
    LOG_TRACE(Lib_NpCommon, "mutex={:p}", fmt::ptr(mutex));
    return sceNpMutexUnlock(mutex);
}

u32 PS4_SYSV_ABI sceNpLwMutexInit(Libraries::Kernel::PthreadMutexT* mutex, const char* name,
                                  u64 flags) {
    LOG_DEBUG(Lib_NpCommon, "mutex={:p} name={:p} flags={:#x}", fmt::ptr(mutex), fmt::ptr(name),
              flags);
    return sceNpMutexInit(mutex, name, flags);
}

s32 PS4_SYSV_ABI sceNpLwMutexDestroy(Libraries::Kernel::PthreadMutexT* mutex) {
    LOG_DEBUG(Lib_NpCommon, "mutex={:p}", fmt::ptr(mutex));
    return sceNpMutexDestroy(mutex);
}

u32 PS4_SYSV_ABI sceNpLwMutexTryLock(Libraries::Kernel::PthreadMutexT* mutex) {
    LOG_TRACE(Lib_NpCommon, "mutex={:p}", fmt::ptr(mutex));
    return sceNpMutexTryLock(mutex);
}

s32 PS4_SYSV_ABI sceNpCondInit(Libraries::Kernel::PthreadCondT* cond, const char* name, u64 flags) {
    LOG_DEBUG(Lib_NpCommon, "cond={:p} name={:p} flags={:#x}", fmt::ptr(cond), fmt::ptr(name),
              flags);

    Libraries::Kernel::PthreadCondAttrT attr = nullptr;
    int rc = Libkernel()->posix_pthread_condattr_init(&attr);
    if (rc == 0) {
        rc = Libkernel()->scePthreadCondInit(cond, &attr, name);
        Libkernel()->posix_pthread_condattr_destroy(&attr);
    }
    return NormalizeNpCommonResult(rc);
}

s32 PS4_SYSV_ABI sceNpCondDestroy(Libraries::Kernel::PthreadCondT* cond) {
    LOG_DEBUG(Lib_NpCommon, "cond={:p}", fmt::ptr(cond));
    return NormalizeNpCommonResult(Libkernel()->posix_pthread_cond_destroy(cond));
}

s32 PS4_SYSV_ABI sceNpCondSignal(Libraries::Kernel::PthreadCondT* cond) {
    LOG_DEBUG(Lib_NpCommon, "cond={:p}", fmt::ptr(cond));
    return NormalizeNpCommonResult(Libkernel()->posix_pthread_cond_signal(cond));
}

s32 PS4_SYSV_ABI sceNpCondTimedwait(Libraries::Kernel::PthreadCondT* cond,
                                    Libraries::Kernel::PthreadMutexT* mutex, u32 usec) {
    LOG_DEBUG(Lib_NpCommon, "cond={:p} mutex={:p} usec={:#x}", fmt::ptr(cond), fmt::ptr(mutex),
              usec);
    if (usec == 0) {
        return NormalizeNpCommonResult(Libkernel()->posix_pthread_cond_wait(cond, mutex));
    }
    const s32 rc =
        NormalizeNpCommonResult(Libkernel()->posix_pthread_cond_reltimedwait_np(cond, mutex, usec));
    if (rc == ORBIS_KERNEL_ERROR_ETIMEDOUT) {
        return ORBIS_NP_LW_COND_ERROR_TIMEDOUT;
    }
    return rc;
}

s32 PS4_SYSV_ABI sceNpCreateThread(Libraries::Kernel::PthreadT* thread, NpThreadEntry start_routine,
                                   void* arg, s32 priority, u64 stack_size, u64 affinity_mask,
                                   const char* name) {
    LOG_DEBUG(Lib_NpCommon,
              "thread={:p} start={:#x} arg={:p} priority={} stack={:#x} "
              "affinity={:#x} name={:p}",
              fmt::ptr(thread), reinterpret_cast<u64>(start_routine), fmt::ptr(arg), priority,
              stack_size, affinity_mask, fmt::ptr(name));

    Libraries::Kernel::PthreadAttrT attr = nullptr;
    int rc = Libkernel()->posix_pthread_attr_init(&attr);
    if (rc != 0) {
        return NormalizeNpCommonResult(rc);
    }

    rc = Libkernel()->posix_pthread_attr_setstacksize(&attr, static_cast<size_t>(stack_size));
    if (rc == 0) {
        if (priority != 0) {
            s32 sdk_version = 0;
            rc = Libkernel()->sceKernelGetCompiledSdkVersion(&sdk_version);
            if (rc >= 0 && sdk_version >= 0x2500000) {
                rc = Libkernel()->posix_pthread_attr_setinheritsched(&attr, 0);
                if (rc == 0) {
                    rc = Libkernel()->posix_pthread_attr_setschedpolicy(
                        &attr, Libraries::Kernel::SchedPolicy::Fifo);
                }
            }
            if (rc >= 0) {
                Libraries::Kernel::SchedParam param{.sched_priority = priority};
                rc = Libkernel()->posix_pthread_attr_setschedparam(&attr, &param);
            }
        }
        if (rc == 0 && affinity_mask != 0) {
            rc = Libkernel()->scePthreadAttrSetaffinity(&attr, affinity_mask);
        }
        if (rc == 0) {
            rc = Libkernel()->posix_pthread_create_name_np(thread, &attr, start_routine, arg, name);
        }
    }

    Libkernel()->posix_pthread_attr_destroy(&attr);
    return NormalizeNpCommonResult(rc);
}

u32 PS4_SYSV_ABI sceNpJoinThread(Libraries::Kernel::PthreadT thread, void** ret) {
    LOG_DEBUG(Lib_NpCommon, "thread={:p} ret={:p}", fmt::ptr(thread), fmt::ptr(ret));
    return static_cast<u32>(NormalizeNpCommonResult(Libkernel()->posix_pthread_join(thread, ret)));
}

s32 PS4_SYSV_ABI sceNpGetSystemClockUsec(s64* usec) {
    LOG_DEBUG(Lib_NpCommon, "usec={:p}", fmt::ptr(usec));
    Libraries::Kernel::OrbisKernelTimespec ts{};
    const s32 rc =
        Libkernel()->sceKernelClockGettime(Libraries::Kernel::ORBIS_CLOCK_MONOTONIC, &ts);
    if (rc == ORBIS_OK) {
        *usec = ts.tv_sec * 1000000 + ts.tv_nsec / 1000;
    }
    return rc;
}

s32 PS4_SYSV_ABI sceNpGetPlatformType(const OrbisNpId* npid) {
    LOG_DEBUG(Lib_NpCommon, "np_id={:p}", fmt::ptr(npid));

    if (npid == nullptr) {
        return ORBIS_NP_ERROR_INVALID_ARGUMENT;
    }

    static constexpr u32 kTagPs3 = 0x00337370;  // "ps3"
    static constexpr u32 kTagVita = 0x32707370; // "psp2(VITA)"
    static constexpr u32 kTagPs4 = 0x00347370;  // "ps4"

    if (npid->opt[4] == 0) {
        return OrbisNpPlatformType::None;
    }
    u32 tag = 0;
    std::memcpy(&tag, npid->opt + 4, sizeof(tag));
    switch (tag) {
    case kTagPs3:
        return OrbisNpPlatformType::PS3;
    case kTagVita:
        return OrbisNpPlatformType::Vita;
    case kTagPs4:
        return OrbisNpPlatformType::PS4;
    default:
        return ORBIS_NP_ERROR_INVALID_PLATFORM_TYPE;
    }
}

s32 PS4_SYSV_ABI sceNpIntIsValidOnlineId(const OrbisNpOnlineId* id) {
    LOG_DEBUG(Lib_NpCommon, "online_id={:p}", fmt::ptr(id));

    if (id == nullptr || id->term != 0) {
        return 0;
    }

    const size_t len = strnlen(id->data, ORBIS_NP_ONLINEID_MAX_LENGTH + 1);
    if (len < 3 || len > ORBIS_NP_ONLINEID_MAX_LENGTH) {
        return 0;
    }

    const unsigned char first = static_cast<unsigned char>(id->data[0]);
    if (!std::isalnum(first)) {
        return 0;
    }

    for (size_t i = 1; i < len; ++i) {
        const unsigned char c = static_cast<unsigned char>(id->data[i]);
        if (std::isalnum(c) || c == '_' || c == '-') {
            continue;
        }
        return 0;
    }

    return 1;
}

void PS4_SYSV_ABI sceNpGetSdkVersion(char* version_buf) {
    LOG_DEBUG(Lib_NpCommon, "called");
    // Real library has no parameter checks, so I guess this is purely for internal use?
    Libraries::Kernel::SwVersionStruct sw_version{};
    sw_version.struct_size = 0x28;
    Libkernel()->sceKernelGetSystemSwVersion(&sw_version);
    u32 sw_hex = sw_version.hex_representation;
    snprintf(version_buf, 8, "%d.%02d", ((sw_hex >> 0x18) & 0xf) + ((sw_hex >> 0x1c) * 10),
             ((sw_hex >> 0x10) & 0xf) + (((sw_hex >> 0x14) & 0xf) * 10));
}

s32 PS4_SYSV_ABI sceNpCalloutInitCtx(OrbisNpCalloutContext* callout_ctx, const char* name,
                                     u64 stack_size, s32 priority, u64 affinity_mask) {
    LOG_DEBUG(Lib_NpCommon, "ctx={:p} name={:p} stack={:#x} priority={} affinity={:#x}",
              fmt::ptr(callout_ctx), fmt::ptr(name), stack_size, priority, affinity_mask);

    s32 rc = ORBIS_NP_CALLOUT_ERROR_ALREADY_INITIALIZED;
    if (callout_ctx->active < 1) {
        callout_ctx->stop_requested = 0;
        callout_ctx->head = nullptr;
        rc = static_cast<s32>(sceNpMutexInit(&callout_ctx->mutex, name, 1));
        if (rc >= 0) {
            rc = sceNpCondInit(&callout_ctx->cond, name, 0);
            if (rc >= 0) {
                rc = sceNpCreateThread(&callout_ctx->thread, NpCalloutThreadMain, callout_ctx,
                                       priority, stack_size, affinity_mask, name);
                if (rc >= 0) {
                    callout_ctx->active = 1;
                    return ORBIS_OK;
                }
                sceNpCondDestroy(&callout_ctx->cond);
            }
            sceNpMutexDestroy(&callout_ctx->mutex);
        }
    }
    return rc;
}

s32 PS4_SYSV_ABI sceNpCalloutStartOnCtx(OrbisNpCalloutContext* callout_ctx,
                                        OrbisNpCalloutEntry* entry, u64 delay_usec, u64 handler,
                                        u64 arg) {
    LOG_DEBUG(Lib_NpCommon, "ctx={:p} callout={:p} delay={:#x} handler={:p} arg={:#x}",
              fmt::ptr(callout_ctx), fmt::ptr(entry), delay_usec,
              fmt::ptr(reinterpret_cast<void*>(static_cast<uintptr_t>(handler))), arg);

    if (callout_ctx->active == 0) {
        return ORBIS_NP_CALLOUT_ERROR_NOT_INITIALIZED;
    }

    entry->next = nullptr;
    entry->handler = reinterpret_cast<OrbisNpCalloutHandler>(handler);
    entry->arg = arg;
    sceNpGetSystemClockUsec(&entry->deadline_usec);
    entry->deadline_usec += static_cast<s64>(static_cast<u32>(delay_usec));

    sceNpMutexLock(&callout_ctx->mutex);

    for (auto* cur = callout_ctx->head; cur != nullptr; cur = cur->next) {
        if (cur == entry) {
            sceNpMutexUnlock(&callout_ctx->mutex);
            return ORBIS_NP_CALLOUT_ERROR_DUPLICATE_ENTRY;
        }
    }

    OrbisNpCalloutEntry** prev_next = &callout_ctx->head;
    for (auto* cur = callout_ctx->head; cur != nullptr; cur = cur->next) {
        if (cur->deadline_usec >= entry->deadline_usec) {
            break;
        }
        prev_next = &cur->next;
    }

    entry->next = *prev_next;
    *prev_next = entry;
    sceNpCondSignal(&callout_ctx->cond);
    sceNpMutexUnlock(&callout_ctx->mutex);
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpCalloutStartOnCtx64(OrbisNpCalloutContext* callout_ctx,
                                          OrbisNpCalloutEntry* entry, s64 delay_usec, u64 handler,
                                          u64 arg) {
    LOG_DEBUG(Lib_NpCommon, "ctx={:p} callout={:p} delay={} handler={:p} arg={:#x}",
              fmt::ptr(callout_ctx), fmt::ptr(entry), delay_usec,
              fmt::ptr(reinterpret_cast<void*>(static_cast<uintptr_t>(handler))), arg);

    if (callout_ctx->active == 0) {
        return ORBIS_NP_CALLOUT_ERROR_NOT_INITIALIZED;
    }

    entry->next = nullptr;
    entry->handler = reinterpret_cast<OrbisNpCalloutHandler>(handler);
    entry->arg = arg;
    sceNpGetSystemClockUsec(&entry->deadline_usec);
    entry->deadline_usec += delay_usec;

    sceNpMutexLock(&callout_ctx->mutex);

    for (auto* cur = callout_ctx->head; cur != nullptr; cur = cur->next) {
        if (cur == entry) {
            sceNpMutexUnlock(&callout_ctx->mutex);
            return ORBIS_NP_CALLOUT_ERROR_DUPLICATE_ENTRY;
        }
    }

    OrbisNpCalloutEntry** prev_next = &callout_ctx->head;
    for (auto* cur = callout_ctx->head; cur != nullptr; cur = cur->next) {
        if (cur->deadline_usec >= entry->deadline_usec) {
            break;
        }
        prev_next = &cur->next;
    }

    entry->next = *prev_next;
    *prev_next = entry;
    sceNpCondSignal(&callout_ctx->cond);
    sceNpMutexUnlock(&callout_ctx->mutex);
    return ORBIS_OK;
}

s32 PS4_SYSV_ABI sceNpCalloutStopOnCtx(OrbisNpCalloutContext* callout_ctx,
                                       OrbisNpCalloutEntry* entry, u32* removed) {
    LOG_DEBUG(Lib_NpCommon, "ctx={:p} callout={:p} removed={:p}", fmt::ptr(callout_ctx),
              fmt::ptr(entry), fmt::ptr(removed));

    if (callout_ctx->active == 0) {
        return ORBIS_NP_CALLOUT_ERROR_NOT_INITIALIZED;
    }

    sceNpMutexLock(&callout_ctx->mutex);
    u32 found = 0;
    OrbisNpCalloutEntry** prev_next = &callout_ctx->head;
    for (auto* cur = callout_ctx->head; cur != nullptr; cur = cur->next) {
        if (cur == entry) {
            *prev_next = cur->next;
            found = 1;
            break;
        }
        prev_next = &cur->next;
    }
    if (removed != nullptr) {
        *removed = found;
    }
    sceNpMutexUnlock(&callout_ctx->mutex);
    return ORBIS_OK;
}

void PS4_SYSV_ABI sceNpCalloutTermCtx(OrbisNpCalloutContext* callout_ctx) {
    LOG_DEBUG(Lib_NpCommon, "ctx={:p}", fmt::ptr(callout_ctx));

    if (callout_ctx->active != 0) {
        sceNpMutexLock(&callout_ctx->mutex);
        callout_ctx->stop_requested = 1;
        sceNpCondSignal(&callout_ctx->cond);
        sceNpMutexUnlock(&callout_ctx->mutex);
        sceNpJoinThread(callout_ctx->thread, nullptr);
        sceNpCondDestroy(&callout_ctx->cond);
        sceNpMutexDestroy(&callout_ctx->mutex);
        callout_ctx->active = 0;
    }
}

void RegisterLib(HleModuleDefinition& module) {
    g_libkernel = &module.AddImports<LibkernelImports>("libkernel", "libkernel", 1);
    g_bound_libkernel.store(nullptr, std::memory_order_relaxed);

    module.AddExports("libSceNpCommonCompat", 1, "libSceNpCommon",
                      Hle::Export::Func<&sceNpCmpNpId, "i8UmXTSq7N4">,
                      Hle::Export::Func<&sceNpCmpNpIdInOrder, "TcwEFnakiSc">,
                      Hle::Export::Func<&sceNpCmpOnlineId, "dj+O5aD2a0Q">,
                      Hle::Export::Func<&sceNpCondDestroy, "1a+iY5YUJcI">,
                      Hle::Export::Func<&sceNpCalloutInitCtx, "9+m5nRdJ-wQ">,
                      Hle::Export::Func<&sceNpCalloutTermCtx, "AqJ4xkWsV+I">,
                      Hle::Export::Func<&sceNpLwMutexLock, "18j+qk6dRwk">,
                      Hle::Export::Func<&sceNpLwMutexInit, "1CiXI-MyEKs">,
                      Hle::Export::Func<&sceNpLwMutexDestroy, "4zxevggtYrQ">,
                      Hle::Export::Func<&sceNpLwMutexUnlock, "CQG2oyx1-nM">,
                      Hle::Export::Func<&sceNpMutexTryLock, "DuslmoqQ+nk">,
                      Hle::Export::Func<&sceNpJoinThread, "EjMsfO3GCIA">,
                      Hle::Export::Func<&sceNpCalloutStartOnCtx, "fClnlkZmA6k">,
                      Hle::Export::Func<&sceNpCreateThread, "fhJ5uKzcn0w">,
                      Hle::Export::Func<&sceNpIntIsValidOnlineId, "hkeX9iuCwlI">,
                      Hle::Export::Func<&sceNpLwMutexTryLock, "hp0kVgu5Fxw">,
                      Hle::Export::Func<&sceNpCalloutStopOnCtx, "in19gH7G040">,
                      Hle::Export::Func<&sceNpMutexDestroy, "lQ11BpMM4LU">,
                      Hle::Export::Func<&sceNpCalloutStartOnCtx64, "lpr66Gby8dQ">,
                      Hle::Export::Func<&sceNpMutexUnlock, "oZyb9ktuCpA">,
                      Hle::Export::Func<&sceNpGetSystemClockUsec, "PVVsRmMkO1g">,
                      Hle::Export::Func<&sceNpCondInit, "q2tsVO3lM4A">,
                      Hle::Export::Func<&sceNpMutexLock, "r9Bet+s6fKc">,
                      Hle::Export::Func<&sceNpGetPlatformType, "sXVQUIGmk2U">,
                      Hle::Export::Func<&sceNpCondTimedwait, "ss2xO9IJxKQ">,
                      Hle::Export::Func<&sceNpMutexInit, "uEwag-0YZPc">,
                      Hle::Export::Func<&sceNpCondSignal, "uMJFOA62mVU">);

    module.AddExports("libSceNpCommon", 1, "libSceNpCommon",
                      Hle::Export::Func<&sceNpCmpNpId, "i8UmXTSq7N4">,
                      Hle::Export::Func<&sceNpCmpNpIdInOrder, "TcwEFnakiSc">,
                      Hle::Export::Func<&sceNpCmpOnlineId, "dj+O5aD2a0Q">,
                      Hle::Export::Func<&sceNpCondDestroy, "1a+iY5YUJcI">,
                      Hle::Export::Func<&sceNpCalloutInitCtx, "9+m5nRdJ-wQ">,
                      Hle::Export::Func<&sceNpCalloutTermCtx, "AqJ4xkWsV+I">,
                      Hle::Export::Func<&sceNpLwMutexLock, "18j+qk6dRwk">,
                      Hle::Export::Func<&sceNpLwMutexInit, "1CiXI-MyEKs">,
                      Hle::Export::Func<&sceNpLwMutexDestroy, "4zxevggtYrQ">,
                      Hle::Export::Func<&sceNpLwMutexUnlock, "CQG2oyx1-nM">,
                      Hle::Export::Func<&sceNpMutexTryLock, "DuslmoqQ+nk">,
                      Hle::Export::Func<&sceNpJoinThread, "EjMsfO3GCIA">,
                      Hle::Export::Func<&sceNpCalloutStartOnCtx, "fClnlkZmA6k">,
                      Hle::Export::Func<&sceNpCreateThread, "fhJ5uKzcn0w">,
                      Hle::Export::Func<&sceNpIntIsValidOnlineId, "hkeX9iuCwlI">,
                      Hle::Export::Func<&sceNpLwMutexTryLock, "hp0kVgu5Fxw">,
                      Hle::Export::Func<&sceNpCalloutStopOnCtx, "in19gH7G040">,
                      Hle::Export::Func<&sceNpMutexDestroy, "lQ11BpMM4LU">,
                      Hle::Export::Func<&sceNpCalloutStartOnCtx64, "lpr66Gby8dQ">,
                      Hle::Export::Func<&sceNpMutexUnlock, "oZyb9ktuCpA">,
                      Hle::Export::Func<&sceNpGetSystemClockUsec, "PVVsRmMkO1g">,
                      Hle::Export::Func<&sceNpCondInit, "q2tsVO3lM4A">,
                      Hle::Export::Func<&sceNpMutexLock, "r9Bet+s6fKc">,
                      Hle::Export::Func<&sceNpGetPlatformType, "sXVQUIGmk2U">,
                      Hle::Export::Func<&sceNpCondTimedwait, "ss2xO9IJxKQ">,
                      Hle::Export::Func<&sceNpMutexInit, "uEwag-0YZPc">,
                      Hle::Export::Func<&sceNpCondSignal, "uMJFOA62mVU">,
                      Hle::Export::Func<&sceNpGetSdkVersion, "Pglk7zFj0DI">);
};

} // namespace Libraries::Np::NpCommon
