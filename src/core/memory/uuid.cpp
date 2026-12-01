// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include <array>
#include <bit>
#include <chrono>
#include <cstring>
#include <random>

#include "core/memory/mutex.h"
#include "core/memory/uuid.h"

namespace Core {

namespace {

struct UuidState {
    Mtx mtx;
    u64 last_time = 0;
    u16 clock_seq = 0;
    std::array<u8, 6> node{};
    bool node_initialized = false;

    UuidState() {
        MtxInit(&mtx, "UUID generator mutex lock");
    }
};

UuidState g_uuid_state;

} // namespace

// Matches kernel.c kern_uuidgen (0xffffffff824440f0)
void KernUuidgen(KernelUuid* store, size_t count) {
    u64 timestamp = 0;
    u16 seq = 0;
    std::array<u8, 6> node{};

    MtxLock(&g_uuid_state.mtx);
    std::random_device rd;
    if (!g_uuid_state.node_initialized) {
        for (auto& b : g_uuid_state.node) {
            b = static_cast<u8>(rd());
        }
        g_uuid_state.node[0] |= 1; // RFC 4122 multicast bit for random node ID
        g_uuid_state.node_initialized = true;
    }
    node = g_uuid_state.node;

    // 100-ns ticks since UUID epoch (1582-10-15 00:00:00 UTC)
    constexpr u64 UuidEpochOffset = 0x01b21dd213814000ULL;
    const auto now = std::chrono::system_clock::now().time_since_epoch();
    const u64 ticks_100ns =
        static_cast<u64>(std::chrono::duration_cast<std::chrono::nanoseconds>(now).count()) /
        100ULL;
    timestamp = (ticks_100ns + UuidEpochOffset) & 0x0fffffffffffffffULL;

    if (g_uuid_state.last_time == 0) {
        g_uuid_state.clock_seq = static_cast<u16>(rd()) & 0x3fffu;
    } else if (timestamp <= g_uuid_state.last_time) {
        g_uuid_state.clock_seq = static_cast<u16>(g_uuid_state.clock_seq + 1) & 0x3fffu;
    }
    g_uuid_state.last_time =
        (timestamp + static_cast<u64>(count) - 1ULL) & 0x0fffffffffffffffULL;
    seq = g_uuid_state.clock_seq;
    MtxUnlock(&g_uuid_state.mtx);

    const u16 clock_seq_be = std::byteswap(static_cast<u16>(seq | 0x8000u));
    u64 word1 = 0;
    std::memcpy(&word1, &clock_seq_be, sizeof(clock_seq_be));
    std::memcpy(reinterpret_cast<u8*>(&word1) + 2, node.data(), node.size());

    auto* out = reinterpret_cast<u64*>(store);
    for (size_t i = 0; i < count; ++i) {
        out[0] = (timestamp & 0x0fffffffffffffffULL) | 0x1000000000000000ULL;
        out[1] = word1;
        out += 2;
        ++timestamp;
    }
}

// Matches kernel.c sys_uuidgen (392, 0xffffffff82444390)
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
