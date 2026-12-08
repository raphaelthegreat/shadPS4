// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include <bit>
#include <cstring>
#include <mutex>
#include <random>
#include "core/kernel/mutex.h"
#include "core/kernel/time.h"
#include "core/kernel/uuid.h"

namespace Core {

namespace {

constexpr size_t UuidNodeLen = 6;

struct UuidPrivate {
    union {
        u64 ll;
        struct {
            u32 low;
            u16 mid;
            u16 hi;
        } x;
    } time;
    u16 seq;
    u16 node[UuidNodeLen >> 1];
};
static_assert(sizeof(UuidPrivate) == 16);

UuidPrivate uuid_last{};

Mtx& GetUuidMutex() {
    static Mtx uuid_mutex;
    static std::once_flag init_flag;
    std::call_once(init_flag, [] { MtxInit(&uuid_mutex, "UUID generator mutex lock"); });
    return uuid_mutex;
}

void UuidNode(u16* node) {
    std::random_device rd;
    for (size_t i = 0; i < (UuidNodeLen >> 1); ++i) {
        node[i] = static_cast<u16>(rd());
    }
    *reinterpret_cast<u8*>(node) |= 0x01;
}

u64 UuidTime() {
    KernelBintime bt{};
    u64 time = 0x01B21DD213814000ULL;

    BinTime(&bt);
    time += static_cast<u64>(bt.sec) * 10'000'000ULL;
    time += (10'000'000ULL * static_cast<u32>(bt.frac >> 32)) >> 32;
    return time & ((1ULL << 60) - 1ULL);
}

} // namespace

void KernUuidgen(KernelUuid* store, size_t count) {
    UuidPrivate uuid{};
    u64 time = 0;

    Mtx& uuid_mutex = GetUuidMutex();
    MtxLock(&uuid_mutex);

    UuidNode(uuid.node);
    time = UuidTime();

    if (uuid_last.time.ll == 0ULL || uuid_last.node[0] != uuid.node[0] ||
        uuid_last.node[1] != uuid.node[1] || uuid_last.node[2] != uuid.node[2]) {
        std::random_device rd;
        uuid.seq = static_cast<u16>(rd()) & 0x3fffu;
    } else if (uuid_last.time.ll >= time) {
        uuid.seq = static_cast<u16>(uuid_last.seq + 1) & 0x3fffu;
    } else {
        uuid.seq = uuid_last.seq;
    }

    uuid_last = uuid;
    uuid_last.time.ll = (time + static_cast<u64>(count) - 1ULL) & ((1ULL << 60) - 1ULL);

    MtxUnlock(&uuid_mutex);

    uuid.seq = std::byteswap(static_cast<u16>(uuid.seq | 0x8000u));

    for (size_t n = 0; n < count; ++n) {
        uuid.time.x.low = static_cast<u32>(time);
        uuid.time.x.mid = static_cast<u16>(time >> 32);
        uuid.time.x.hi = (static_cast<u16>(time >> 48) & 0xfffu) | (1u << 12);
        std::memcpy(&store[n], &uuid, sizeof(KernelUuid));
        ++time;
    }
}

KernelError SysUuidgen(KThread&, KernelUuid* store, s32 count) {
    if (static_cast<u32>(count - 1) >= 0x800u) {
        return KernelError::Inval;
    }
    if (store == nullptr) {
        return KernelError::Fault;
    }
    KernUuidgen(store, static_cast<size_t>(count));
    return KernelError::Ok;
}

} // namespace Core
