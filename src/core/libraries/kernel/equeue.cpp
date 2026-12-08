// SPDX-FileCopyrightText: Copyright 2024-2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include "common/logging/log.h"
#include "core/libraries/kernel/equeue.h"
#include "core/libraries/kernel/kernel.h"
#include "core/libraries/kernel/orbis_error.h"
#include "core/libraries/kernel/posix_error.h"
#include "core/libraries/kernel/time.h"
#include "core/libraries/libs.h"
#include "core/kernel/errno.h"
#include "core/kernel/event.h"
#include "core/kernel/namedobj.h"
#include "core/kernel/syscalls.h"
#include "core/kernel/thr.h"
#include "core/kernel/vfs_syscalls.h"

namespace Libraries::Kernel {

namespace {

constexpr u32 NamedObjEqueueType = 0x107;
constexpr s32 ClockProctime = 15;
constexpr u32 NoteTrigger = 0x01000000u;

s32 KeventRegisterOne(OrbisKernelEqueue eq, const OrbisKernelEvent& kev) {
    if (posix_kevent(static_cast<s32>(eq), &kev, 1, nullptr, 0, nullptr) < 0) {
        return ErrnoToSceKernelError(*__Error());
    }
    return ORBIS_OK;
}

} // namespace

s32 PS4_SYSV_ABI posix_kqueue() {
    const auto res = Core::SysKqueue(Core::CurThread());
    if (res.error != Core::KernelError::Ok) {
        *__Error() = Core::ToErrno(res.error);
        return -1;
    }
    return static_cast<s32>(res.ret0);
}

s32 PS4_SYSV_ABI posix_kevent(s32 kq, const OrbisKernelEvent* changelist, s32 nchanges,
                              OrbisKernelEvent* eventlist, s32 nevents,
                              const OrbisKernelTimespec* timeout) {
    const auto res = Core::Syscall(Core::SysKevent, kq,
                                   reinterpret_cast<const Core::Kevent*>(changelist), nchanges,
                                   reinterpret_cast<Core::Kevent*>(eventlist), nevents, timeout);
    if (res.error != Core::KernelError::Ok) {
        *__Error() = Core::ToErrno(res.error);
        return -1;
    }
    return static_cast<s32>(res.ret0);
}

int PS4_SYSV_ABI sceKernelCreateEqueue(OrbisKernelEqueue* eq, const char* name) {
    if (eq == nullptr || name == nullptr) {
        return ORBIS_KERNEL_ERROR_EINVAL;
    }

    const s32 fd = posix_kqueue();
    if (fd < 0) {
        return ErrnoToSceKernelError(*__Error());
    }

    const auto named = Core::SysNamedObjCreate(
        Core::CurThread(), name, reinterpret_cast<void*>(static_cast<intptr_t>(fd)),
        NamedObjEqueueType);
    if (named.error != Core::KernelError::Ok) {
        Core::SysClose(Core::CurThread(), fd);
        return ErrnoToSceKernelError(Core::ToErrno(named.error));
    }

    *eq = static_cast<OrbisKernelEqueue>((named.ret0 << 32) | static_cast<u32>(fd));
    LOG_DEBUG(Kernel_Event, "name = {}, eq = {:#x} (fd = {})", name, *eq, fd);
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceKernelDeleteEqueue(OrbisKernelEqueue eq) {
    LOG_DEBUG(Kernel_Event, "eq = {:#x}", eq);
    const auto del_err = Core::SysNamedObjDelete(
        Core::CurThread(), static_cast<s32>(static_cast<u64>(eq) >> 32), NamedObjEqueueType);
    if (del_err != Core::KernelError::Ok) {
        if (del_err == Core::KernelError::Srch) {
            return ORBIS_KERNEL_ERROR_EBADF;
        }
        return ErrnoToSceKernelError(Core::ToErrno(del_err));
    }

    const auto close_err = Core::SysClose(Core::CurThread(), static_cast<s32>(eq));
    if (close_err != Core::KernelError::Ok) {
        return ErrnoToSceKernelError(Core::ToErrno(close_err));
    }
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceKernelWaitEqueue(OrbisKernelEqueue eq, OrbisKernelEvent* ev, int num, int* out,
                                     OrbisKernelUseconds* timo) {
    if (ev == nullptr || num < 1) {
        return ORBIS_KERNEL_ERROR_EINVAL;
    }

    const s32 fd = static_cast<s32>(eq);
    s32 ret = 0;

    if (timo == nullptr) {
        do {
            ret = posix_kevent(fd, nullptr, 0, ev, num, nullptr);
            if (ret >= 0) {
                break;
            }
            if (*__Error() != POSIX_EINTR) {
                return ErrnoToSceKernelError(*__Error());
            }
        } while (true);
    } else if (*timo == 0) {
        OrbisKernelTimespec zero_ts{0, 0};
        do {
            ret = posix_kevent(fd, nullptr, 0, ev, num, &zero_ts);
            if (ret >= 0) {
                break;
            }
            if (*__Error() != POSIX_EINTR) {
                return ErrnoToSceKernelError(*__Error());
            }
        } while (true);
    } else {
        OrbisKernelTimespec rem{
            .tv_sec = static_cast<s64>(*timo / 1000000u),
            .tv_nsec = static_cast<s64>(*timo % 1000000u) * 1000,
        };
        s64 start_sec = 0;
        s64 start_nsec = 0;
        Core::KernClockGettime(Core::Clock::Proctime, start_sec, start_nsec);

        while (true) {
            ret = posix_kevent(fd, nullptr, 0, ev, num, &rem);
            if (ret >= 0) {
                break;
            }
            if (*__Error() != POSIX_EINTR) {
                return ErrnoToSceKernelError(*__Error());
            }
            s64 now_sec = 0;
            s64 now_nsec = 0;
            Core::KernClockGettime(Core::Clock::Proctime, now_sec, now_nsec);
            s64 elapsed_sec = now_sec - start_sec;
            s64 elapsed_nsec = now_nsec - start_nsec;
            if (elapsed_nsec < 0) {
                --elapsed_sec;
                elapsed_nsec += 1000000000LL;
            }
            rem.tv_sec -= elapsed_sec;
            rem.tv_nsec -= elapsed_nsec;
            if (rem.tv_nsec < 0) {
                --rem.tv_sec;
                rem.tv_nsec += 1000000000LL;
            }
            if (rem.tv_sec < 0) {
                ret = 0;
                break;
            }
            start_sec = now_sec;
            start_nsec = now_nsec;
        }
    }

    if (ret == 0) {
        if (out != nullptr) {
            *out = 0;
        }
        return ORBIS_KERNEL_ERROR_ETIMEDOUT;
    }

    if (out != nullptr) {
        *out = ret;
    }
    return ORBIS_OK;
}

int PS4_SYSV_ABI sceKernelAddTimerEvent(OrbisKernelEqueue eq, int id, OrbisKernelUseconds usec,
                                        void* udata) {
    OrbisKernelEvent kev{};
    kev.ident = static_cast<u64>(static_cast<s64>(id));
    kev.filter = OrbisKernelEvent::Filter::Timer;
    kev.flags = OrbisKernelEvent::Flags::Add;
    kev.data = static_cast<u64>(usec) / 1000u;
    kev.udata = udata;
    return KeventRegisterOne(eq, kev);
}

int PS4_SYSV_ABI sceKernelDeleteTimerEvent(OrbisKernelEqueue eq, int id) {
    OrbisKernelEvent kev{};
    kev.ident = static_cast<u64>(static_cast<s64>(id));
    kev.filter = OrbisKernelEvent::Filter::Timer;
    kev.flags = OrbisKernelEvent::Flags::Delete;
    return KeventRegisterOne(eq, kev);
}

s32 PS4_SYSV_ABI sceKernelAddHRTimerEvent(OrbisKernelEqueue eq, int id, OrbisKernelTimespec* ts,
                                          void* udata) {
    if (ts == nullptr) {
        return ORBIS_KERNEL_ERROR_EFAULT;
    }
    OrbisKernelBintime bt{
        .sec = ts->tv_sec,
        .frac = static_cast<s64>(static_cast<u64>(ts->tv_nsec) * 0x44b82fa09ULL),
    };
    OrbisKernelEvent kev{};
    kev.ident = static_cast<u64>(static_cast<s64>(id));
    kev.filter = OrbisKernelEvent::Filter::HrTimer;
    kev.flags = OrbisKernelEvent::Flags::Add | OrbisKernelEvent::Flags::OneShot;
    kev.data = reinterpret_cast<u64>(&bt);
    kev.udata = udata;
    return KeventRegisterOne(eq, kev);
}

int PS4_SYSV_ABI sceKernelDeleteHRTimerEvent(OrbisKernelEqueue eq, int id) {
    OrbisKernelEvent kev{};
    kev.ident = static_cast<u64>(static_cast<s64>(id));
    kev.filter = OrbisKernelEvent::Filter::HrTimer;
    kev.flags = OrbisKernelEvent::Flags::Delete;
    return KeventRegisterOne(eq, kev);
}

int PS4_SYSV_ABI sceKernelAddUserEvent(OrbisKernelEqueue eq, int id) {
    OrbisKernelEvent kev{};
    kev.ident = static_cast<u64>(static_cast<s64>(id));
    kev.filter = OrbisKernelEvent::Filter::User;
    kev.flags = OrbisKernelEvent::Flags::Add;
    return KeventRegisterOne(eq, kev);
}

int PS4_SYSV_ABI sceKernelAddUserEventEdge(OrbisKernelEqueue eq, int id) {
    OrbisKernelEvent kev{};
    kev.ident = static_cast<u64>(static_cast<s64>(id));
    kev.filter = OrbisKernelEvent::Filter::User;
    kev.flags = OrbisKernelEvent::Flags::Add | OrbisKernelEvent::Flags::Clear;
    return KeventRegisterOne(eq, kev);
}

int PS4_SYSV_ABI sceKernelDeleteUserEvent(OrbisKernelEqueue eq, int id) {
    OrbisKernelEvent kev{};
    kev.ident = static_cast<u64>(static_cast<s64>(id));
    kev.filter = OrbisKernelEvent::Filter::User;
    kev.flags = OrbisKernelEvent::Flags::Delete;
    return KeventRegisterOne(eq, kev);
}

int PS4_SYSV_ABI sceKernelTriggerUserEvent(OrbisKernelEqueue eq, int id, void* udata) {
    OrbisKernelEvent kev{};
    kev.ident = static_cast<u64>(static_cast<s64>(id));
    kev.filter = OrbisKernelEvent::Filter::User;
    kev.flags = 0;
    kev.fflags = NoteTrigger;
    kev.udata = udata;
    return KeventRegisterOne(eq, kev);
}

int PS4_SYSV_ABI sceKernelAddReadEvent(OrbisKernelEqueue eq, int fd, size_t size, void* udata) {
    OrbisKernelEvent kev{};
    kev.ident = static_cast<u64>(static_cast<s64>(fd));
    kev.filter = OrbisKernelEvent::Filter::Read;
    kev.flags = OrbisKernelEvent::Flags::Add;
    kev.fflags = size != 0 ? 1u : 0u;
    kev.data = size;
    kev.udata = udata;
    return KeventRegisterOne(eq, kev);
}

int PS4_SYSV_ABI sceKernelDeleteReadEvent(OrbisKernelEqueue eq, int fd) {
    OrbisKernelEvent kev{};
    kev.ident = static_cast<u64>(static_cast<s64>(fd));
    kev.filter = OrbisKernelEvent::Filter::Read;
    kev.flags = OrbisKernelEvent::Flags::Delete;
    return KeventRegisterOne(eq, kev);
}

int PS4_SYSV_ABI sceKernelAddWriteEvent(OrbisKernelEqueue eq, int fd, size_t size, void* udata) {
    OrbisKernelEvent kev{};
    kev.ident = static_cast<u64>(static_cast<s64>(fd));
    kev.filter = OrbisKernelEvent::Filter::Write;
    kev.flags = OrbisKernelEvent::Flags::Add;
    kev.fflags = size != 0 ? 1u : 0u;
    kev.data = size;
    kev.udata = udata;
    return KeventRegisterOne(eq, kev);
}

int PS4_SYSV_ABI sceKernelDeleteWriteEvent(OrbisKernelEqueue eq, int fd) {
    OrbisKernelEvent kev{};
    kev.ident = static_cast<u64>(static_cast<s64>(fd));
    kev.filter = OrbisKernelEvent::Filter::Write;
    kev.flags = OrbisKernelEvent::Flags::Delete;
    return KeventRegisterOne(eq, kev);
}

int PS4_SYSV_ABI sceKernelAddFileEvent(OrbisKernelEqueue eq, int fd, u32 fflags, void* udata) {
    if ((fflags & 0xffffff90u) != 0) {
        return ORBIS_KERNEL_ERROR_EINVAL;
    }
    OrbisKernelEvent kev{};
    kev.ident = static_cast<u64>(static_cast<s64>(fd));
    kev.filter = OrbisKernelEvent::Filter::Vnode;
    kev.flags = OrbisKernelEvent::Flags::Add;
    kev.fflags = fflags;
    kev.udata = udata;
    return KeventRegisterOne(eq, kev);
}

int PS4_SYSV_ABI sceKernelDeleteFileEvent(OrbisKernelEqueue eq, int fd) {
    OrbisKernelEvent kev{};
    kev.ident = static_cast<u64>(static_cast<s64>(fd));
    kev.filter = OrbisKernelEvent::Filter::Vnode;
    kev.flags = OrbisKernelEvent::Flags::Delete;
    return KeventRegisterOne(eq, kev);
}

void* PS4_SYSV_ABI sceKernelGetEventUserData(const OrbisKernelEvent* ev) {
    return ev->udata;
}

u64 PS4_SYSV_ABI sceKernelGetEventId(const OrbisKernelEvent* ev) {
    return ev->ident;
}

int PS4_SYSV_ABI sceKernelGetEventFilter(const OrbisKernelEvent* ev) {
    return static_cast<int>(ev->filter);
}

u64 PS4_SYSV_ABI sceKernelGetEventData(const OrbisKernelEvent* ev) {
    return ev->data;
}

u32 PS4_SYSV_ABI sceKernelGetEventFflags(const OrbisKernelEvent* ev) {
    return ev->fflags;
}

int PS4_SYSV_ABI sceKernelGetEventError(const OrbisKernelEvent* ev) {
    return (ev->flags & OrbisKernelEvent::Flags::Error) ? static_cast<int>(ev->data) : 0;
}

void RegisterEventQueue(HleModuleDefinition& module) {
    auto& lib_posix = module.AddLibrary("libScePosix", 1, "libkernel");
    lib_posix.Export<&posix_kqueue>("nh2IFMgKTv8");
    lib_posix.Export<&posix_kevent>("RW-GEfpnsqg");

    auto& lib = module.AddLibrary("libkernel", 1, "libkernel");
    lib.Export<&posix_kqueue>("nh2IFMgKTv8");
    lib.Export<&posix_kevent>("RW-GEfpnsqg");
    lib.Export<&sceKernelCreateEqueue>("D0OdFMjp46I");
    lib.Export<&sceKernelDeleteEqueue>("jpFjmgAC5AE");
    lib.Export<&sceKernelWaitEqueue>("fzyMKs9kim0");
    lib.Export<&sceKernelGetEventUserData>("vz+pg2zdopI");
    lib.Export<&sceKernelAddUserEvent>("4R6-OvI2cEA");
    lib.Export<&sceKernelAddUserEventEdge>("WDszmSbWuDk");
    lib.Export<&sceKernelAddHRTimerEvent>("R74tt43xP6k");
    lib.Export<&sceKernelDeleteHRTimerEvent>("J+LF6LwObXU");
    lib.Export<&sceKernelAddTimerEvent>("57ZK+ODEXWY");
    lib.Export<&sceKernelDeleteTimerEvent>("YWQFUyXIVdU");
    lib.Export<&sceKernelTriggerUserEvent>("F6e0kwo4cnk");
    lib.Export<&sceKernelDeleteUserEvent>("LJDwdSNTnDg");
    lib.Export<&sceKernelAddReadEvent>("VHCS3rCd0PM");
    lib.Export<&sceKernelDeleteReadEvent>("JxJ4tfgKlXA");
    lib.Export<&sceKernelAddWriteEvent>("R-tyYMpYaxY");
    lib.Export<&sceKernelDeleteWriteEvent>("cBGTk8S92XM");
    lib.Export<&sceKernelAddFileEvent>("cG3t15OK4Ow");
    lib.Export<&sceKernelDeleteFileEvent>("UmXngHKB6is");
    lib.Export<&sceKernelGetEventId>("mJ7aghmgvfc");
    lib.Export<&sceKernelGetEventFilter>("23CPPI1tyBY");
    lib.Export<&sceKernelGetEventData>("kwGyyjohI50");
    lib.Export<&sceKernelGetEventFflags>("Q0qr9AyqJSk");
    lib.Export<&sceKernelGetEventError>("Uu-iDFC9aUc");
}

} // namespace Libraries::Kernel
