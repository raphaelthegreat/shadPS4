// SPDX-FileCopyrightText: Copyright 2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include <algorithm>
#include <cstring>
#include <mutex>

#include "core/kernel/dynlib.h"
#include "core/kernel/process.h"
#include "core/kernel/thr.h"

namespace Core {

KernelError SysRandomizedPath(KThread& td, const char* p_src, char* p_dst, u64* p_len) {
    if (p_src != nullptr) {
        // Non-privileged (game) process path: priv_check(PRIV_SET_RANDOMIZED_PATH) returns EPERM.
        return KernelError::Perm;
    }

    s64 dst_len = 0;
    if (p_dst != nullptr && p_len != nullptr) {
        dst_len = static_cast<s64>(*p_len);
    }

    char str_out[256];
    size_t plen = 0;
    {
        std::scoped_lock lk{td.td_proc->p_mtx};
        const std::string& rpath = td.td_proc->p_randomized_path;
        if (!rpath.empty()) {
            plen = std::min(rpath.size() + 1, sizeof(str_out));
            std::memcpy(str_out, rpath.data(), plen - 1);
            str_out[plen - 1] = '\0';
        }
    }

    if (dst_len > 0 && plen > 0) {
        if (static_cast<size_t>(dst_len) < plen) {
            std::memcpy(p_dst, str_out, static_cast<size_t>(dst_len - 1));
            p_dst[dst_len - 1] = '\0';
        } else {
            std::memcpy(p_dst, str_out, plen);
        }
    }

    if (p_len != nullptr) {
        *p_len = static_cast<u64>(plen);
    }
    return KernelError::Ok;
}

} // namespace Core
