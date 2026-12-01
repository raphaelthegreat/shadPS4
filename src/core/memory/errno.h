// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <cerrno>
#include "common/types.h"

namespace Core {

/// FreeBSD / PS4 kernel error codes (errno).
/// Kernel functions return KernelError::Ok (0) on success or a positive POSIX error number
/// (or negative internal kernel control codes Restart / JustReturn). Userspace libkernel
/// translates positive values into `errno` or Orbis `0x80020000 | err` codes.
enum class KernelError : s32 {
    JustReturn = -2,
    Restart = -1,
    Ok = 0,
    Perm = 1,
    NoEnt = 2,
    Srch = 3,
    Intr = 4,
    Io = 5,
    NxIo = 6,
    TooBig = 7,
    NoExec = 8,
    BadF = 9,
    Child = 10,
    DeadLk = 11,
    NoMem = 12,
    Acces = 13,
    Fault = 14,
    NotBlk = 15,
    Busy = 16,
    Exist = 17,
    XDev = 18,
    NoDev = 19,
    NotDir = 20,
    IsDir = 21,
    Inval = 22,
    NFile = 23,
    MFile = 24,
    NotTy = 25,
    TxtBsy = 26,
    FBig = 27,
    NoSpc = 28,
    SPipe = 29,
    RoFs = 30,
    MLink = 31,
    Pipe = 32,
    Dom = 33,
    Range = 34,
    Again = 35,
    WouldBlock = 35,
    InProgress = 36,
    Already = 37,
    NotSock = 38,
    DestAddrReq = 39,
    MsgSize = 40,
    Prototype = 41,
    NoProtoOpt = 42,
    ProtoNoSupport = 43,
    SocktNoSupport = 44,
    OpNotSupp = 45,
    NotSup = 45,
    PfNoSupport = 46,
    AfNoSupport = 47,
    AddrInUse = 48,
    AddrNotAvail = 49,
    NetDown = 50,
    NetUnreach = 51,
    NetReset = 52,
    ConnAborted = 53,
    ConnReset = 54,
    NoBufs = 55,
    IsConn = 56,
    NotConn = 57,
    Shutdown = 58,
    TooManyRefs = 59,
    TimedOut = 60,
    ConnRefused = 61,
    Loop = 62,
    NameTooLong = 63,
    HostDown = 64,
    HostUnreach = 65,
    NotEmpty = 66,
    ProcLim = 67,
    Users = 68,
    DQuot = 69,
    Stale = 70,
    Remote = 71,
    BadRpc = 72,
    RpcMismatch = 73,
    ProgUnavail = 74,
    ProgMismatch = 75,
    ProcUnavail = 76,
    NoLck = 77,
    NoSys = 78,
    FType = 79,
    Auth = 80,
    NeedAuth = 81,
    IdRm = 82,
    NoMsg = 83,
    Overflow = 84,
    Canceled = 85,
    IlSeq = 86,
    NoAttr = 87,
    Doofus = 88,
    BadMsg = 89,
    MultiHop = 90,
    NoLink = 91,
    Proto = 92,
    NotCapable = 93,
    CapMode = 94,
    NoBlk = 95,
    Icv = 96,
    NoPlayGoEnt = 97,
    Revoke = 98,
    SdkVersion = 99,
    Start = 100,
    Stop = 101,
    Invalid2Mb = 102,
    Last = 102,
    FPos = 152,
    AdHoc = 160,
    InactiveDisabled = 163,
    NetNoData = 164,
    NetDesc = 165,
    NetDescTimedOut = 166,
    NetIntr = 167,
    Return = 205,
    NoData = 1040,
    NoSr = 1050,
    NoStr = 1051,
    NotRecoverable = 1056,
    Other = 1062,
    OwnerDead = 1064,
    Time = 1074,
};

constexpr s32 ToErrno(KernelError err) noexcept {
    return static_cast<s32>(err);
}

constexpr KernelError SceErrorToKernelError(s32 sce_error) noexcept {
    constexpr s32 OrbisKernelErrorUnknown = static_cast<s32>(0x80020000);
    return static_cast<KernelError>(sce_error - OrbisKernelErrorUnknown);
}

constexpr KernelError NativeErrnoToKernelError(s32 e) noexcept {
    switch (e) {
    case 0:
        return KernelError::Ok;
    case EPERM:
        return KernelError::Perm;
    case ENOENT:
        return KernelError::NoEnt;
    case EINTR:
        return KernelError::Intr;
    case EDEADLK:
        return KernelError::DeadLk;
    case ENOMEM:
        return KernelError::NoMem;
    case EACCES:
        return KernelError::Acces;
    case EFAULT:
        return KernelError::Fault;
    case EINVAL:
        return KernelError::Inval;
    case ENOSPC:
        return KernelError::NoSpc;
    case ERANGE:
        return KernelError::Range;
    case EAGAIN:
        return KernelError::Again;
    case ETIMEDOUT:
        return KernelError::TimedOut;
    default:
        return static_cast<KernelError>(e);
    }
}

constexpr s32 format_as(KernelError err) noexcept {
    return ToErrno(err);
}

} // namespace Core
