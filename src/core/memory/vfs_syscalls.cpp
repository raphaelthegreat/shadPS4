// SPDX-FileCopyrightText: Copyright 2025-2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include <chrono>
#include <climits>
#include <condition_variable>
#include <cstdint>
#include <cstring>
#include <map>
#include <mutex>
#include <unordered_map>

#ifdef _WIN32
#include <sys/utime.h>
#else
#include <sys/time.h>
#endif
#include <ranges>
#include <thread>
#include <vector>
#include <magic_enum/magic_enum.hpp>

#include "common/assert.h"
#include "common/error.h"
#include "common/logging/log.h"
#include "common/scope_exit.h"
#include "common/singleton.h"
#include "common/string_util.h"
#include "core/file_sys/devices/console_device.h"
#include "core/file_sys/devices/deci_tty_device.h"
#include "core/file_sys/devices/dipsw_device.h"
#include "core/file_sys/devices/dmem_device.h"
#include "core/file_sys/devices/logger.h"
#include "core/file_sys/devices/nop_device.h"
#include "core/file_sys/devices/random_device.h"
#include "core/file_sys/devices/rng_device.h"
#include "core/file_sys/devices/srandom_device.h"
#include "core/file_sys/devices/urandom_device.h"
#include "core/file_sys/devices/zero_device.h"
#include "core/file_sys/directories/normal_directory.h"
#include "core/file_sys/directories/pfs_directory.h"
#include "core/file_sys/fs.h"
#include "core/libraries/kernel/file_system.h"
#include "core/libraries/net/net_kernel.h"
#include "core/memory/kernel.h"
#include "core/libraries/kernel/kernel.h"
#include "core/memory/event.h"
#include "core/memory/vfs_syscalls.h"

#ifdef _WIN32
#include <io.h>
#include <winsock2.h>
#else
#include <sys/select.h>
#include <sys/stat.h>
#endif

namespace D = Core::Devices;
namespace fs = std::filesystem;
using FactoryDevice = std::function<std::shared_ptr<D::BaseDevice>(u32, const char*, int, u16)>;

#define GET_DEVICE_FD(fd)                                                                          \
    [](u32, const char*, int, u16) {                                                               \
        return Common::Singleton<Core::FileSys::HandleTable>::Instance()->GetFile(fd)->device;     \
    }

// prefix path, only dev devices
static std::map<std::string, FactoryDevice> available_device = {
    // clang-format off
    {"/dev/stdin", GET_DEVICE_FD(0)},
    {"/dev/stdout", GET_DEVICE_FD(1)},
    {"/dev/stderr", GET_DEVICE_FD(2)},

    {"/dev/fd/0", GET_DEVICE_FD(0)},
    {"/dev/fd/1", GET_DEVICE_FD(1)},
    {"/dev/fd/2", GET_DEVICE_FD(2)},

    {"/dev/deci_stdin", GET_DEVICE_FD(0)},
    {"/dev/deci_stdout", GET_DEVICE_FD(1)},
    {"/dev/deci_stderr", GET_DEVICE_FD(2)},

    {"/dev/null", &D::NopDevice::Create},

    {"/dev/urandom",  &D::URandomDevice::Create },
    {"/dev/random",   &D::RandomDevice::Create },
    {"/dev/srandom",  &D::SRandomDevice::Create },
    {"/dev/console",  &D::ConsoleDevice::Create },
    {"/dev/deci_tty6",&D::DeciTtyDevice::Create },
    {"/dev/deci_tty7",&D::DeciTtyDevice::Create },
    {"/dev/rng",      &D::RngDevice::Create },
    {"/dev/zero",  &D::ZeroDevice::Create },
    {"/dev/dipsw", &D::DipswDevice::Create },
    {"/dev/dmem0", &D::DmemDevice::Create },
    {"/dev/dmem1", &D::DmemDevice::Create },
    {"/dev/dmem2", &D::DmemDevice::Create },
    // clang-format on
};

namespace Core {

using namespace Libraries::Kernel;

namespace {

// Temporary bridge for Libraries::Net::Kernel* socket operations which still report errors
// through their installed errno callback until net syscalls are moved into the kernel.
KernelError LastNetError() {
    return static_cast<KernelError>(*Libraries::Kernel::__Error());
}

} // namespace


namespace {

struct FlockKey {
    Common::FS::FileIdentity identity{};
    std::string fallback_name{};

    bool HasIdentity() const {
        return identity.device != 0 || identity.file_lo != 0 || identity.file_hi != 0;
    }

    bool operator==(const FlockKey& o) const {
        if (HasIdentity() && o.HasIdentity()) {
            return identity == o.identity;
        }
        if (!HasIdentity() && !o.HasIdentity()) {
            return fallback_name == o.fallback_name;
        }
        return false;
    }
};

struct FlockKeyHash {
    size_t operator()(const FlockKey& k) const noexcept {
        if (k.HasIdentity()) {
            size_t h = std::hash<u64>{}(k.identity.device);
            h ^= std::hash<u64>{}(k.identity.file_lo) + 0x9e3779b9 + (h << 6) + (h >> 2);
            h ^= std::hash<u64>{}(k.identity.file_hi) + 0x9e3779b9 + (h << 6) + (h >> 2);
            return h;
        }
        return std::hash<std::string>{}(k.fallback_name);
    }
};

struct FlockState {
    std::mutex mtx;
    std::condition_variable cv;
    bool is_exclusive = false;
    Core::FileSys::File* exclusive_owner = nullptr;
    std::unordered_map<Core::FileSys::File*, u32> shared_holders;
    u32 total_waiters = 0;
};

std::mutex g_flock_map_mtx;
std::unordered_map<FlockKey, std::shared_ptr<FlockState>, FlockKeyHash> g_flock_states;

FlockKey GetFileLockKey(Core::FileSys::File* file) {
    if (!file->m_host_name.empty()) {
        if (auto info = Common::FS::GetFileInfo(file->m_host_name)) {
            return FlockKey{.identity = info->identity};
        }
        return FlockKey{.fallback_name = file->m_host_name.string()};
    }
    return FlockKey{.fallback_name = file->m_guest_name};
}

void ReleaseFlockState(Core::FileSys::File* file) {
    const FlockKey key = GetFileLockKey(file);
    std::shared_ptr<FlockState> state;
    {
        std::scoped_lock lock{g_flock_map_mtx};
        auto it = g_flock_states.find(key);
        if (it != g_flock_states.end()) {
            state = it->second;
        }
    }
    if (state) {
        std::scoped_lock lock{state->mtx};
        bool changed = false;
        if (state->is_exclusive && state->exclusive_owner == file) {
            state->is_exclusive = false;
            state->exclusive_owner = nullptr;
            changed = true;
        }
        if (state->shared_holders.erase(file) > 0) {
            changed = true;
        }
        if (changed) {
            state->cv.notify_all();
        }
        if (!state->is_exclusive && state->shared_holders.empty() && state->total_waiters == 0) {
            std::scoped_lock map_lock{g_flock_map_mtx};
            if (!state->is_exclusive && state->shared_holders.empty() &&
                state->total_waiters == 0) {
                g_flock_states.erase(key);
            }
        }
    }
}

} // anonymous namespace

SyscallResult SysOpen(KThread&, const char* raw_path, s32 flags, u16 mode) {
    if (raw_path == nullptr) {
        return SyscallResult::Err(KernelError::Fault);
    }

    LOG_INFO(Kernel_Fs, "path = {} flags = {:#x} mode = {:#o}", raw_path, flags, mode);

    if (raw_path[0] == '\0') {
        return SyscallResult::Err(KernelError::NoEnt);
    }

    auto* h = Common::Singleton<Core::FileSys::HandleTable>::Instance();
    auto* mnt = Common::Singleton<Core::FileSys::MntPoints>::Instance();

    bool read = (flags & 0x3) == ORBIS_KERNEL_O_RDONLY;
    bool write = (flags & 0x3) == ORBIS_KERNEL_O_WRONLY;
    bool rdwr = (flags & 0x3) == ORBIS_KERNEL_O_RDWR;

    constexpr s32 OExec = 0x40000;
    if ((flags & OExec) != 0) {
        if ((flags & 0x3) != 0) {
            LOG_ERROR(Kernel_Fs, "Opening path {} failed, invalid flags {:#x}", raw_path, flags);
            return SyscallResult::Err(KernelError::Inval);
        }
    } else if (!read && !write && !rdwr) {
        // Start by checking for invalid flags.
        LOG_ERROR(Kernel_Fs, "Opening path {} failed, invalid flags {:#x}", raw_path, flags);
        return SyscallResult::Err(KernelError::Inval);
    }

    if (strlen(raw_path) >= ORBIS_MAX_PATH) {
                LOG_ERROR(Kernel_Fs, "Opening path {} failed, path is too long", raw_path);
        return SyscallResult::Err(KernelError::NameTooLong);
    }

    bool nonblock = (flags & ORBIS_KERNEL_O_NONBLOCK) != 0;
    // Flags fsync and sync behave the same
    bool sync = (flags & ORBIS_KERNEL_O_SYNC) != 0 || (flags & ORBIS_KERNEL_O_FSYNC) != 0;
    bool create = (flags & ORBIS_KERNEL_O_CREAT) != 0;
    bool truncate = (flags & ORBIS_KERNEL_O_TRUNC) != 0;
    bool excl = (flags & ORBIS_KERNEL_O_EXCL) != 0;
    bool dsync = (flags & ORBIS_KERNEL_O_DSYNC) != 0;
    bool direct = (flags & ORBIS_KERNEL_O_DIRECT) != 0;
    bool directory = (flags & ORBIS_KERNEL_O_DIRECTORY) != 0;

    if (truncate && !write && !rdwr) {
                LOG_ERROR(Kernel_Fs, "Opening path {} failed, O_TRUNC specified without write access",
                  raw_path);
        return SyscallResult::Err(KernelError::Inval);
    }

    if (sync || direct || dsync || nonblock) {
        LOG_WARNING(Kernel_Fs, "flags {:#x} not fully handled", flags);
    }

    const auto sanitized_path = Core::FileSys::MntPoints::SanitizeGuestPath(raw_path);
    if (!sanitized_path) {
                LOG_ERROR(Kernel_Fs, "Opening path {} failed, invalid path", raw_path);
        return SyscallResult::Err(KernelError::Inval);
    }
    const std::string& path = *sanitized_path;
    u32 handle = h->CreateHandle();
    auto* file = h->GetFile(handle);
    file->m_flags = flags;

    if (path.starts_with("/dev/")) {
        for (const auto& [prefix, factory] : available_device) {
            if (path == prefix) {
                file->is_opened = true;
                file->type = Core::FileSys::FileType::Device;
                file->m_guest_name = path;
                file->device = factory(handle, path.data(), flags, mode);
                return SyscallResult::Ok(static_cast<u64>(handle));
            }
        }
    }

    bool read_only = false;
    file->m_guest_name = path;
    file->m_host_name = mnt->GetHostPath(file->m_guest_name, &read_only);
    bool exists = mnt->Exists(file->m_guest_name);

    if (create) {
        if (excl && exists) {
            // Error if file exists
            h->DeleteHandle(handle);
                        LOG_ERROR(Kernel_Fs, "Creating {} failed, file already exists", raw_path);
            return SyscallResult::Err(KernelError::Exist);
        }

        if (!exists) {
            if (read_only) {
                // Can't create files in a read only directory
                h->DeleteHandle(handle);
                                LOG_ERROR(Kernel_Fs, "Creating {} failed, path is read-only", raw_path);
                return SyscallResult::Err(KernelError::RoFs);
            }
            const auto parent = fs::path(file->m_guest_name).parent_path().generic_string();
            if (!mnt->IsDirectory(parent)) {
                h->DeleteHandle(handle);
                                LOG_ERROR(Kernel_Fs, "Creating {} failed, parent is not a directory", raw_path);
                return SyscallResult::Err(mnt->Exists(parent) ? KernelError::NotDir : KernelError::NoEnt);
            }
            // Create a file if it doesn't exist
            Common::FS::IOFile out(file->m_host_name, Common::FS::FileAccessMode::Create);
            mnt->InvalidateCache(file->m_guest_name);
        }
    } else if (!exists) {
        // If we're not creating a file, and it doesn't exist, return ENOENT
        h->DeleteHandle(handle);
                LOG_ERROR(Kernel_Fs, "Opening path {} failed, file does not exist", raw_path);
        return SyscallResult::Err(KernelError::NoEnt);
    }

    if (mnt->IsDirectory(file->m_guest_name) || directory) {
        // Directories can be opened even if the directory flag isn't set.
        // In these cases, error behavior is identical to the directory code path.
        directory = true;
    }

    if (directory) {
        if (!mnt->IsDirectory(file->m_guest_name)) {
            // If the opened file is not a directory, return ENOTDIR.
            // This will trigger when create & directory is specified, this is expected.
            h->DeleteHandle(handle);
                        LOG_ERROR(Kernel_Fs, "Opening directory {} failed, file is not a directory", raw_path);
            return SyscallResult::Err(KernelError::NotDir);
        }

        if (write || rdwr) {
            // Cannot open directories with any type of write access
            h->DeleteHandle(handle);
                        LOG_ERROR(Kernel_Fs, "Opening directory {} failed, cannot open directories for writing",
                      raw_path);
            return SyscallResult::Err(KernelError::IsDir);
        }

        if (truncate) {
            // Cannot open directories with truncate
            h->DeleteHandle(handle);
                        LOG_ERROR(Kernel_Fs, "Opening directory {} failed, cannot truncate directories",
                      raw_path);
            return SyscallResult::Err(KernelError::IsDir);
        }

        file->type = Core::FileSys::FileType::Directory;
        file->is_opened = true;
        if (file->m_guest_name.starts_with("/app0") || file->m_guest_name.starts_with("/addcont")) {
            // TODO: Properly identify type for paths like "/app0/.."
            file->directory = Core::Directories::PfsDirectory::Create(file->m_guest_name);
        } else {
            file->directory = Core::Directories::NormalDirectory::Create(file->m_guest_name);
        }
    } else {
        file->type = Core::FileSys::FileType::Regular;

        // Reject writes to read-only mounts up front, so we can report
        // the right errno instead of a generic open failure.
        if ((write || rdwr || truncate) && read_only) {
            h->DeleteHandle(handle);
                        LOG_ERROR(Kernel_Fs, "Opening {} for writing failed, path is read-only", raw_path);
            return SyscallResult::Err(KernelError::RoFs);
        }

        // Map the guest open flags onto a single host access mode.
        // O_APPEND is not part of it, it is applied per write (see SeekToEndIfAppend).
        Common::FS::FileAccessMode access_mode;
        if (read) {
            access_mode = Common::FS::FileAccessMode::Read;
        } else if (write) {
            access_mode = Common::FS::FileAccessMode::Write;
        } else if (rdwr) {
            access_mode = Common::FS::FileAccessMode::ReadWrite;
        } else {
            access_mode = Common::FS::FileAccessMode::Read;
        }

        file->handle = mnt->Open(file->m_guest_name, access_mode);
        if (!file->handle || !file->handle->IsOpen()) {
            h->DeleteHandle(handle);
            auto mount = mnt->GetMount(raw_path);
                        LOG_ERROR(Kernel_Fs, "Opening {} failed, backend did not serve the file", raw_path);
            return SyscallResult::Err(mount ? (write || rdwr || truncate) && mount->read_only ? KernelError::RoFs : KernelError::Io
                      : KernelError::Inval);
        }

        if (truncate) {
            if (auto* host = file->handle->GetHostFile()) {
                host->SetSize(0);
            }
        }
    }

    file->is_opened = true;
    return SyscallResult::Ok(static_cast<u64>(handle));
}

SyscallResult SysOpenat(KThread& td, s32 fd, const char* path, s32 flags, u16 mode) {
    if (path == nullptr) {
        return SyscallResult::Err(KernelError::Fault);
    }
    if (path[0] == '\0') {
        return SyscallResult::Err(KernelError::NoEnt);
    }

    // AT_FDCWD (-100) or absolute path resolves relative to the current directory
    if (path[0] == '/' || fd == -100) {
        return SysOpen(td, path, flags, mode);
    }

    if (fd < 0) {
        return SyscallResult::Err(KernelError::BadF);
    }

    auto* h = Common::Singleton<Core::FileSys::HandleTable>::Instance();
    auto* file = h->GetFile(fd);
    if (file == nullptr) {
        return SyscallResult::Err(KernelError::BadF);
    }

    if (file->type != Core::FileSys::FileType::Directory) {
        return SyscallResult::Err(KernelError::NotDir);
    }

    std::string combined = file->m_guest_name;
    if (!combined.empty() && combined.back() != '/') {
        combined += '/';
    }
    combined += path;
    return SysOpen(td, combined.c_str(), flags, mode);
}

SyscallResult SysPipe(KThread&) {
    s32 fildes[2]{};
    const s32 ret = Libraries::Net::sys_socketpair(Libraries::Net::ORBIS_NET_AF_UNIX,
                                                   Libraries::Net::ORBIS_NET_SOCK_STREAM, 0, fildes);
    if (ret < 0) {
        return SyscallResult::Err(LastNetError());
    }
    return SyscallResult::Ok(static_cast<u64>(fildes[0]), static_cast<u64>(fildes[1]));
}

KernelError SysClose(KThread&, s32 fd) {
    if (HasKqueue(fd)) {
        return KqueueClose(fd);
    }
    auto* h = Common::Singleton<Core::FileSys::HandleTable>::Instance();
    auto* file = h->GetFile(fd);
    if (file == nullptr) {
        return KernelError::BadF;
    }
    if (fd < 3) {
        return KernelError::Perm;
    }
    KnoteFdClose(fd);
    if (file->type == Core::FileSys::FileType::Socket) {
        return Libraries::Net::KernelClose(fd) < 0 ? LastNetError() : KernelError::Ok;
    }
    LOG_INFO(Kernel_Fs, "Closing {}", file->m_guest_name);
    if (auto* to_delete = h->UnrefHandle(fd)) {
        ReleaseFlockState(to_delete);
        if (to_delete->type == Core::FileSys::FileType::Regular) {
            to_delete->handle.reset();
        }
        to_delete->is_opened = false;
        delete to_delete;
    }
    return KernelError::Ok;
}

SyscallResult SysFcntl(KThread&, s32 fd, s32 cmd, s64 arg) {
    LOG_TRACE(Kernel_Fs, "fd = {}, cmd = {}, arg = {:#x}", fd, cmd, arg);

    auto* h = Common::Singleton<Core::FileSys::HandleTable>::Instance();
    auto* file = h->GetFile(fd);
    if (file == nullptr) {
        return SyscallResult::Err(KernelError::BadF);
    }

    switch (cmd) {
    case ORBIS_KERNEL_F_DUPFD:
    case ORBIS_KERNEL_F_DUPFD_CLOEXEC: {
        if (arg < 0 || arg >= 1024) {
            return SyscallResult::Err(KernelError::Inval);
        }
        const bool cloexec = (cmd == ORBIS_KERNEL_F_DUPFD_CLOEXEC);
        s32 new_fd = h->DuplicateHandleFrom(fd, static_cast<s32>(arg), cloexec);
        if (new_fd < 0) {
            return SyscallResult::Err(KernelError::MFile);
        }
        if (file->type == Core::FileSys::FileType::Socket) {
            Libraries::Net::KernelDuplicate(fd, new_fd);
        }
        return SyscallResult::Ok(static_cast<u64>(new_fd));
    }
    case ORBIS_KERNEL_F_DUP2FD:
    case ORBIS_KERNEL_F_DUP2FD_CLOEXEC: {
        if (arg < 0 || arg >= 1024) {
            return SyscallResult::Err(KernelError::BadF);
        }
        if (fd == arg) {
            return SyscallResult::Ok(static_cast<u64>(fd));
        }
        if (h->GetFile(static_cast<s32>(arg)) != nullptr) {
            posix_close(static_cast<s32>(arg));
        }
        const bool cloexec = (cmd == ORBIS_KERNEL_F_DUP2FD_CLOEXEC);
        s32 new_fd = h->DuplicateHandleTo(fd, static_cast<s32>(arg), cloexec);
        if (new_fd < 0) {
            return SyscallResult::Err(KernelError::MFile);
        }
        if (file->type == Core::FileSys::FileType::Socket) {
            Libraries::Net::KernelDuplicate(fd, new_fd);
        }
        return SyscallResult::Ok(static_cast<u64>(new_fd));
    }
    case ORBIS_KERNEL_F_GETFD: {
        return SyscallResult::Ok(static_cast<u64>(h->GetFdFlags(fd)));
    }
    case ORBIS_KERNEL_F_SETFD: {
        h->SetFdFlags(fd, static_cast<s32>(arg));
        return SyscallResult::Ok(static_cast<u64>(0));
    }
    case ORBIS_KERNEL_F_GETFL: {
        if (file->type == Core::FileSys::FileType::Socket) {
            const s32 ret = Libraries::Net::KernelFcntl(fd, cmd, arg);
            return ret < 0 ? SyscallResult::Err(LastNetError()) : SyscallResult::Ok(static_cast<u64>(ret));
        }
        return SyscallResult::Ok(static_cast<u64>(file->m_flags.load()));
    }
    case ORBIS_KERNEL_F_SETFL: {
        if (file->type == Core::FileSys::FileType::Socket) {
            const s32 ret = Libraries::Net::KernelFcntl(fd, cmd, arg);
            return ret < 0 ? SyscallResult::Err(LastNetError()) : SyscallResult::Ok(static_cast<u64>(ret));
        }
        constexpr s32 settable =
            ORBIS_KERNEL_O_NONBLOCK | ORBIS_KERNEL_O_APPEND | ORBIS_KERNEL_O_DIRECT;
        s32 current = file->m_flags.load();
        s32 new_flags = (current & ~settable) | (static_cast<s32>(arg) & settable);
        file->m_flags.store(new_flags);
        return SyscallResult::Ok(static_cast<u64>(0));
    }
    case ORBIS_KERNEL_F_GETOWN: {
        return SyscallResult::Ok(static_cast<u64>(1));
    }
    case ORBIS_KERNEL_F_SETOWN: {
        return SyscallResult::Ok(static_cast<u64>(0));
    }
    case ORBIS_KERNEL_F_OGETLK:
    case ORBIS_KERNEL_F_GETLK: {
        if (arg != 0) {
            auto* fl = reinterpret_cast<OrbisKernelFlock*>(arg);
            fl->l_type = ORBIS_KERNEL_F_UNLCK;
        }
        return SyscallResult::Ok(static_cast<u64>(0));
    }
    case ORBIS_KERNEL_F_OSETLK:
    case ORBIS_KERNEL_F_OSETLKW:
    case ORBIS_KERNEL_F_SETLK:
    case ORBIS_KERNEL_F_SETLKW: {
        return SyscallResult::Ok(static_cast<u64>(0));
    }
    case ORBIS_KERNEL_F_READAHEAD:
    case ORBIS_KERNEL_F_RDAHEAD: {
        return SyscallResult::Ok(static_cast<u64>(0));
    }
    default:
        LOG_WARNING(Kernel_Fs, "Unsupported fcntl cmd = {} on fd = {}", cmd, fd);
        return SyscallResult::Err(KernelError::Inval);
    }
}

SyscallResult SysDup(KThread& td, s32 old_fd) {
    LOG_DEBUG(Kernel_Fs, "old_fd = {}", old_fd);
    return SysFcntl(td, old_fd, ORBIS_KERNEL_F_DUPFD, 0);
}

SyscallResult SysDup2(KThread& td, s32 old_fd, s32 new_fd) {
    LOG_DEBUG(Kernel_Fs, "old_fd = {}, new_fd = {}", old_fd, new_fd);
    if (old_fd == new_fd) {
        auto* h = Common::Singleton<Core::FileSys::HandleTable>::Instance();
        auto* file = h->GetFile(old_fd);
        if (file == nullptr || !file->is_opened) {
            return SyscallResult::Err(KernelError::BadF);
        }
        return SyscallResult::Ok(static_cast<u64>(new_fd));
    }
    return SysFcntl(td, old_fd, ORBIS_KERNEL_F_DUP2FD, new_fd);
}

// With O_APPEND set, every write goes to the end of the file. Checked per write because
// fcntl(F_SETFL) can toggle it. The caller must hold file->m_mutex.
static bool SeekToEndIfAppend(Core::FileSys::File* file) {
    if ((file->m_flags.load() & ORBIS_KERNEL_O_APPEND) == 0) {
        return true;
    }
    return file->Seek(0, Common::FS::SeekOrigin::End);
}

SyscallResult SysWrite(KThread&, s32 fd, const void* buf, u64 nbytes) {
    if (nbytes >= 0x80000000ULL) {
        return SyscallResult::Err(KernelError::Inval);
    }
    if (nbytes > 0 && buf == nullptr) {
        return SyscallResult::Err(KernelError::Fault);
    }

    auto* h = Common::Singleton<Core::FileSys::HandleTable>::Instance();
    auto* file = h->GetFile(fd);
    if (file == nullptr) {
        return SyscallResult::Err(KernelError::BadF);
    }

    if (file->type == Core::FileSys::FileType::Socket) {
        const s64 ret = Libraries::Net::KernelWrite(fd, buf, nbytes);
        return ret < 0 ? SyscallResult::Err(LastNetError()) : SyscallResult::Ok(static_cast<u64>(ret));
    }
    std::scoped_lock lk{file->m_mutex};
    if (file->type == Core::FileSys::FileType::Device) {
        s64 result = file->device->write(buf, nbytes);
        if (result < 0) {
            return SyscallResult::Err(SceErrorToKernelError(static_cast<s32>(result)));
        }
        return SyscallResult::Ok(static_cast<u64>(result));
    } else if (file->type == Core::FileSys::FileType::Directory) {
        return SyscallResult::Err(KernelError::IsDir);
    }

    if (file->IsReadOnly()) {
        return SyscallResult::Err(KernelError::BadF);
    }

    if (!SeekToEndIfAppend(file)) {
        return SyscallResult::Err(KernelError::Io);
    }

    return SyscallResult::Ok(static_cast<u64>(file->Write(buf, nbytes)));
}

static thread_local std::vector<u8> file_buf{};

s64 ReadFile(Core::FileSys::File* file, void* buf, u64 nbytes) {
    if (nbytes == 0) {
        return 0;
    }

    const auto* memory = Core::Memory::Instance();
    // Invalidate up to the actual number of bytes that could be read.
    const auto remaining = file->GetSize() - file->Tell();
    memory->InvalidateMemory(reinterpret_cast<VAddr>(buf), std::min<u64>(nbytes, remaining));
    if (file_buf.capacity() < nbytes) {
        file_buf.reserve(nbytes);
    }
    s64 bytes = file->Read(file_buf.data(), nbytes);
    if (bytes < 0) {
        return bytes;
    }
    std::memcpy(buf, file_buf.data(), bytes);
    return bytes;
}

// Matches kernel.c copyinuio (0xffffffff824417a0)
static KernelError ValidateIov(const OrbisKernelIovec* iov, s32 iovcnt) {
    if (iovcnt < 0 || iovcnt > 1024) {
        return KernelError::Inval;
    }
    if (iovcnt > 0 && iov == nullptr) {
        return KernelError::Fault;
    }
    u64 total = 0;
    for (s32 i = 0; i < iovcnt; ++i) {
        if (0x7fffffffULL - total < iov[i].iov_len) {
            return KernelError::Inval;
        }
        total += iov[i].iov_len;
    }
    return KernelError::Ok;
}

SyscallResult SysReadv(KThread&, s32 fd, const OrbisKernelIovec* iov, s32 iovcnt) {
    if (const KernelError err = ValidateIov(iov, iovcnt); err != KernelError::Ok) {
        return SyscallResult::Err(err);
    }

    auto* h = Common::Singleton<Core::FileSys::HandleTable>::Instance();
    auto* file = h->GetFile(fd);
    if (file == nullptr) {
        return SyscallResult::Err(KernelError::BadF);
    }

    std::scoped_lock lk{file->m_mutex};
    if (file->type == Core::FileSys::FileType::Device) {
        s64 result = file->device->readv(iov, iovcnt);
        if (result < 0) {
            return SyscallResult::Err(SceErrorToKernelError(static_cast<s32>(result)));
        }
        return SyscallResult::Ok(static_cast<u64>(result));
    } else if (file->type == Core::FileSys::FileType::Directory) {
        s64 result = file->directory->readv(iov, iovcnt);
        if (result < 0) {
            return SyscallResult::Err(SceErrorToKernelError(static_cast<s32>(result)));
        }
        return SyscallResult::Ok(static_cast<u64>(result));
    }

    if (file->IsWriteOnly()) {
        return SyscallResult::Err(KernelError::BadF);
    }

    s64 total_read = 0;
    for (s32 i = 0; i < iovcnt; i++) {
        if (iov[i].iov_len == 0) {
            continue;
        }
        if (iov[i].iov_base == nullptr) {
            return SyscallResult::Err(KernelError::Fault);
        }
        s64 bytes = ReadFile(file, iov[i].iov_base, iov[i].iov_len);
        if (bytes < 0) {
            if (total_read > 0) {
                return SyscallResult::Ok(static_cast<u64>(total_read));
            }
            return SyscallResult::Err(KernelError::Io);
        }
        total_read += bytes;
        if (static_cast<u64>(bytes) < iov[i].iov_len) {
            break;
        }
    }
    return SyscallResult::Ok(static_cast<u64>(total_read));
}

SyscallResult SysWritev(KThread&, s32 fd, const OrbisKernelIovec* iov, s32 iovcnt) {
    if (const KernelError err = ValidateIov(iov, iovcnt); err != KernelError::Ok) {
        return SyscallResult::Err(err);
    }

    auto* h = Common::Singleton<Core::FileSys::HandleTable>::Instance();
    auto* file = h->GetFile(fd);
    if (file == nullptr) {
        return SyscallResult::Err(KernelError::BadF);
    }

    std::scoped_lock lk{file->m_mutex};

    if (file->type == Core::FileSys::FileType::Device) {
        s64 result = file->device->writev(iov, iovcnt);
        if (result < 0) {
            return SyscallResult::Err(SceErrorToKernelError(static_cast<s32>(result)));
        }
        return SyscallResult::Ok(static_cast<u64>(result));
    } else if (file->type == Core::FileSys::FileType::Directory) {
        return SyscallResult::Err(KernelError::IsDir);
    }

    if (file->IsReadOnly()) {
        return SyscallResult::Err(KernelError::BadF);
    }

    if (!SeekToEndIfAppend(file)) {
        return SyscallResult::Err(KernelError::Io);
    }

    s64 total_written = 0;
    for (s32 i = 0; i < iovcnt; i++) {
        if (iov[i].iov_len == 0) {
            continue;
        }
        if (iov[i].iov_base == nullptr) {
            return SyscallResult::Err(KernelError::Fault);
        }
        s64 bytes = file->Write(iov[i].iov_base, iov[i].iov_len);
        if (bytes < 0) {
            if (total_written > 0) {
                return SyscallResult::Ok(static_cast<u64>(total_written));
            }
            return SyscallResult::Err(KernelError::Io);
        }
        total_written += bytes;
        if (static_cast<u64>(bytes) < iov[i].iov_len) {
            break;
        }
    }
    return SyscallResult::Ok(static_cast<u64>(total_written));
}

SyscallResult SysLseek(KThread&, s32 fd, s64 offset, s32 whence) {
    if (HasKqueue(fd)) {
        return SyscallResult::Err(KernelError::SPipe);
    }
    auto* h = Common::Singleton<Core::FileSys::HandleTable>::Instance();
    auto* file = h->GetFile(fd);
    if (file == nullptr) {
        return SyscallResult::Err(KernelError::BadF);
    }

    std::scoped_lock lk{file->m_mutex};
    if (file->type == Core::FileSys::FileType::Socket ||
        file->type == Core::FileSys::FileType::Equeue) {
        return SyscallResult::Err(KernelError::SPipe);
    }
    if (file->type == Core::FileSys::FileType::Device) {
        s64 result = file->device->lseek(offset, whence);
        if (result < 0) {
            return SyscallResult::Err(SceErrorToKernelError(static_cast<s32>(result)));
        }
        return SyscallResult::Ok(static_cast<u64>(result));
    } else if (file->type == Core::FileSys::FileType::Directory) {
        s64 result = file->directory->lseek(offset, whence);
        if (result < 0) {
            return SyscallResult::Err(SceErrorToKernelError(static_cast<s32>(result)));
        }
        return SyscallResult::Ok(static_cast<u64>(result));
    }

    Common::FS::SeekOrigin origin{};
    if (whence == 0) {
        if (offset < 0) {
            return SyscallResult::Err(KernelError::Inval);
        }
        origin = Common::FS::SeekOrigin::SetOrigin;
    } else if (whence == 1) {
        const s64 cur = file->Tell();
        if (cur < 0 || (offset > 0 && cur > std::numeric_limits<s64>::max() - offset)) {
            return SyscallResult::Err(KernelError::Overflow);
        }
        if (cur + offset < 0) {
            return SyscallResult::Err(KernelError::Inval);
        }
        origin = Common::FS::SeekOrigin::CurrentPosition;
    } else if (whence == 2) {
        const s64 size = static_cast<s64>(file->GetSize());
        if (size < 0 || (offset > 0 && size > std::numeric_limits<s64>::max() - offset)) {
            return SyscallResult::Err(KernelError::Overflow);
        }
        if (size + offset < 0) {
            return SyscallResult::Err(KernelError::Inval);
        }
        origin = Common::FS::SeekOrigin::End;
    } else if (whence == 3 || whence == 4) {
        // SEEK_DATA / SEEK_HOLE not supported by the backend
        return SyscallResult::Err(KernelError::NotTy);
    } else {
        // whence parameter is invalid
        return SyscallResult::Err(KernelError::Inval);
    }

    if (!file->Seek(offset, origin)) {
        if (errno != 0) {
            return SyscallResult::Err(NativeErrnoToKernelError(errno));
        }
        return SyscallResult::Err(KernelError::Io);
    }

    s64 result = file->Tell();
    if (result < 0) {
        return SyscallResult::Err(NativeErrnoToKernelError(errno));
    }
    return SyscallResult::Ok(static_cast<u64>(result));
}

SyscallResult SysRead(KThread&, s32 fd, void* buf, u64 nbytes) {
    if (nbytes >= 0x80000000ULL) {
        return SyscallResult::Err(KernelError::Inval);
    }
    if (nbytes > 0 && buf == nullptr) {
        return SyscallResult::Err(KernelError::Fault);
    }

    auto* h = Common::Singleton<Core::FileSys::HandleTable>::Instance();
    auto* file = h->GetFile(fd);
    if (file == nullptr) {
        return SyscallResult::Err(KernelError::BadF);
    }

    if (file->type == Core::FileSys::FileType::Socket) {
        const s64 ret = Libraries::Net::KernelRead(fd, buf, nbytes);
        return ret < 0 ? SyscallResult::Err(LastNetError()) : SyscallResult::Ok(static_cast<u64>(ret));
    }
    std::scoped_lock lk{file->m_mutex};
    if (file->type == Core::FileSys::FileType::Device) {
        s64 result = file->device->read(buf, nbytes);
        if (result < 0) {
            return SyscallResult::Err(SceErrorToKernelError(static_cast<s32>(result)));
        }
        return SyscallResult::Ok(static_cast<u64>(result));
    } else if (file->type == Core::FileSys::FileType::Directory) {
        s64 result = file->directory->read(buf, nbytes);
        if (result < 0) {
            return SyscallResult::Err(SceErrorToKernelError(static_cast<s32>(result)));
        }
        return SyscallResult::Ok(static_cast<u64>(result));
    }

    if (file->IsWriteOnly()) {
        return SyscallResult::Err(KernelError::BadF);
    }

    return SyscallResult::Ok(static_cast<u64>(ReadFile(file, buf, nbytes)));
}

KernelError SysMkdir(KThread&, const char* path, u16 mode) {
    if (path == nullptr) {
        return KernelError::Fault;
    }
    LOG_INFO(Kernel_Fs, "path = {} mode = {:#o}", path, mode);
    if (strlen(path) >= ORBIS_MAX_PATH) {
        return KernelError::NameTooLong;
    }
    std::string sanitized_path(path);
    while (sanitized_path.length() > 1 && sanitized_path.back() == '/') {
        sanitized_path.pop_back();
    }

    auto* mnt = Common::Singleton<Core::FileSys::MntPoints>::Instance();
    bool ro = false;
    const auto dir_name = mnt->GetHostPath(sanitized_path, &ro);
    LOG_INFO(Kernel_Fs, "path = {} -> host = {}", path, dir_name.string());

    if (mnt->Exists(sanitized_path)) {
        return KernelError::Exist;
    }

    if (ro) {
        return KernelError::RoFs;
    }

    const auto parent = fs::path(sanitized_path).parent_path().generic_string();
    if (!mnt->IsDirectory(parent)) {
        return mnt->Exists(parent) ? KernelError::NotDir : KernelError::NoEnt;
    }

    std::error_code ec;
    if (dir_name.empty() || !fs::create_directory(dir_name, ec)) {
        if (ec == std::errc::no_such_file_or_directory) {
            return KernelError::NoEnt;
        }
        return (ec.value() == EACCES || ec.value() == EPERM) ? KernelError::Acces : KernelError::Io;
    }

    mnt->InvalidateCache(sanitized_path);
    return KernelError::Ok;
}

KernelError SysRmdir(KThread&, const char* path) {
    if (path == nullptr) {
        return KernelError::Fault;
    }
    if (strlen(path) >= ORBIS_MAX_PATH) {
        return KernelError::NameTooLong;
    }
    auto* mnt = Common::Singleton<Core::FileSys::MntPoints>::Instance();
    bool ro = false;

    std::string sanitized_path(path);
    while (sanitized_path.length() > 1 && sanitized_path.back() == '/') {
        sanitized_path.pop_back();
    }

    const auto* mount = mnt->GetMount(sanitized_path);
    if (sanitized_path == "/" || (mount && sanitized_path == mount->mount)) {
        LOG_WARNING(Kernel_Fs, "Cannot remove mount point '{}'", sanitized_path);
        return KernelError::Busy;
    }

    const fs::path dir_name = mnt->GetHostPath(sanitized_path, &ro);
    LOG_INFO(Kernel_Fs, "path = {} -> host = {}", path, dir_name.string());

    if (ro) {
        return KernelError::RoFs;
    }

    std::error_code ec;
    if (dir_name.empty() || !fs::exists(dir_name, ec)) {
        return KernelError::NoEnt;
    }

    if (!fs::is_directory(dir_name, ec)) {
        return KernelError::NotDir;
    }

    fs::remove(dir_name, ec);

    if (ec == std::errc::directory_not_empty) {
        return KernelError::NotEmpty;
    }
    if (ec) {
        LOG_ERROR(Kernel_Fs, "remove failed: {}", ec.message());
        return (ec.value() == EACCES || ec.value() == EPERM) ? KernelError::Acces : KernelError::Io;
    }
    mnt->InvalidateCache(sanitized_path);
    return KernelError::Ok;
}

KernelError SysAccess(KThread&, const char* path, s32 mode) {
    if (path == nullptr) {
        return KernelError::Fault;
    }
    if (path[0] == '\0') {
        return KernelError::NoEnt;
    }
    LOG_INFO(Kernel_Fs, "(PARTIAL) path = {}, mode = {}", path, mode);
    if (strlen(path) >= ORBIS_MAX_PATH) {
        return KernelError::NameTooLong;
    }

    auto* mnt = Common::Singleton<Core::FileSys::MntPoints>::Instance();
    const bool is_root = strncmp(path, "/", 2) == 0;
    if (is_root) {
        LOG_WARNING(Kernel_Fs, "Checking accessibility of filesystem root");
        if (mode & ORBIS_KERNEL_W_OK) {
            return KernelError::RoFs;
        }
        return KernelError::Ok;
    }

    const bool is_dir = mnt->IsDirectory(path);
    const bool is_file = !is_dir && mnt->Exists(path);
    if (!is_dir && !is_file) {
        return KernelError::NoEnt;
    }

    if (mode & ORBIS_KERNEL_W_OK) {
        bool ro = false;
        mnt->GetHostPath(path, &ro);
        if (ro) {
            return KernelError::RoFs;
        }
    }
    return KernelError::Ok;
}

KernelError SysChdir(KThread&, const char* path) {
    if (path == nullptr) {
        return KernelError::Fault;
    }
    LOG_DEBUG(Kernel_Fs, "path = {} denied in sandbox", path);
    return KernelError::Perm;
}

KernelError SysStat(KThread&, const char* path, OrbisKernelStat* sb) {
    if (path == nullptr || sb == nullptr) {
        return KernelError::Fault;
    }
    if (path[0] == '\0') {
        return KernelError::NoEnt;
    }
    LOG_DEBUG(Kernel_Fs, "(PARTIAL) path = {}", path);
    if (strlen(path) >= ORBIS_MAX_PATH) {
        return KernelError::NameTooLong;
    }
    auto* mnt = Common::Singleton<Core::FileSys::MntPoints>::Instance();
    bool is_read_only = false;
    const auto path_name = mnt->GetHostPath(path, &is_read_only);
    std::memset(sb, 0, sizeof(OrbisKernelStat));

    const bool is_dir = mnt->IsDirectory(path);
    const bool is_file = !is_dir && mnt->Exists(path);
    const bool is_root = strncmp(path, "/", 2) == 0;
    if (!is_dir && !is_file && !is_root) {
        return KernelError::NoEnt;
    }
    if (is_root) {
        LOG_WARNING(Kernel_Fs, "Attempting to access filesystem root");
        sb->st_mode = 0000777u | 0040000u;
        sb->st_ino = 2;
        sb->st_nlink = 2;
        sb->st_size = 65536;
        sb->st_blksize = 65536;
        sb->st_blocks = 128;
        return KernelError::Ok;
    }

    // get the difference between file clock and system clock
    const auto now_sys = std::chrono::system_clock::now();
    const auto now_file = fs::file_time_type::clock::now();
    // calculate the file modified time
    std::error_code ec;
    const auto mtime =
        fs::exists(path_name, ec) ? fs::last_write_time(path_name, ec) : fs::file_time_type{};
    const auto mtimestamp = now_sys + (mtime - now_file);

    Core::FileSys::FileStat fst{};
    auto const exists = mnt->Stat(path, fst);

    if (exists && fst.inode != 0) {
        sb->st_ino = fst.inode;
        sb->st_size = static_cast<s64>(fst.size);
        if (fst.mtime_sec != 0 || fst.mtime_nsec != 0) {
            sb->st_mtim.tv_sec = fst.mtime_sec;
            sb->st_mtim.tv_nsec = fst.mtime_nsec;
            sb->st_atim.tv_sec = fst.atime_sec;
            sb->st_atim.tv_nsec = fst.atime_nsec;
            sb->st_ctim.tv_sec = fst.ctime_sec;
            sb->st_ctim.tv_nsec = fst.ctime_nsec;
        } else {
            sb->st_mtim.tv_sec =
                std::chrono::duration_cast<std::chrono::seconds>(mtimestamp.time_since_epoch())
                    .count();
        }
    }

    if (is_dir) {
        sb->st_mode = 0000777u | 0040000u;
        sb->st_nlink = 2;
        sb->st_size = 65536;
        sb->st_blksize = 65536;
        sb->st_blocks = 128;
    } else {
        sb->st_mode = (is_read_only ? 0000555u : 0000666u) | 0100000u;
        sb->st_nlink = 1;
        Core::FileSys::FileStat fst{};
        if (!mnt->Stat(path, fst)) {
            LOG_ERROR(Kernel_Fs, "Could not get metadata for {}", path);
            return KernelError::Io;
        }
        if (fst.inode == 0) {
            return KernelError::Io;
        }
        sb->st_blksize = is_read_only ? 65536 : 32768;
        sb->st_blocks = (sb->st_size + 511) / 512;
        // TODO incomplete
    }

    return KernelError::Ok;
}

KernelError SysLstat(KThread& td, const char* path, OrbisKernelStat* sb) {
    return SysStat(td, path, sb);
}

KernelError KernCheckReachability(const char* path) {
    if (path == nullptr || path[0] != '/') {
        return KernelError::NoEnt;
    }

    const std::string_view view{path};
    auto* mnt = Common::Singleton<Core::FileSys::MntPoints>::Instance();
    auto is_virtual_device_dir = [](const std::string& dir) {
        for (const auto& prefix : available_device | std::views::keys) {
            if (prefix.size() > dir.size() && prefix.starts_with(dir) &&
                prefix[dir.size()] == '/') {
                return true;
            }
        }
        return false;
    };
    auto resolve_component = [mnt](const std::string& parent_dir, std::string_view comp,
                                   bool require_dir, std::string& out_name) -> bool {
        auto dir = mnt->OpenDir(parent_dir.empty() ? "/" : parent_dir);
        if (!dir) {
            return false;
        }
        const std::string lower_comp = Common::ToLower(comp);
        u32 ci_count = 0;
        Core::FileSys::DirEntry ci_entry{};
        Core::FileSys::DirEntry entry{};
        while (dir->Next(entry)) {
            if (entry.name == comp) {
                if (require_dir && !entry.is_directory) {
                    return false;
                }
                out_name = entry.name;
                return true;
            }
            if (Common::ToLower(entry.name) == lower_comp) {
                ++ci_count;
                if (ci_count == 1) {
                    ci_entry = entry;
                }
            }
        }
        if (ci_count == 1 && (!require_dir || ci_entry.is_directory)) {
            out_name = ci_entry.name;
            return true;
        }
        return false;
    };

    std::string cur;
    cur.reserve(ORBIS_MAX_PATH);
    size_t pos = 0;

    while (pos < view.size()) {
        while (pos < view.size() && view[pos] == '/') {
            ++pos;
        }
        if (pos >= view.size()) {
            break;
        }
        const size_t end = view.find('/', pos);
        const bool has_slash = (end != std::string_view::npos);
        const std::string_view comp = view.substr(pos, has_slash ? end - pos : view.size() - pos);
        pos = has_slash ? end + 1 : view.size();

        if (comp == ".") {
            continue;
        }
        if (comp == "..") {
            const size_t slash = cur.rfind('/');
            cur.resize(slash == std::string::npos ? 0 : slash);
            continue;
        }
        if (comp.size() > 255 || cur.size() + 1 + comp.size() >= ORBIS_MAX_PATH) {
            return KernelError::NoEnt;
        }

        std::string resolved;
        const std::string candidate = cur + "/" + std::string(comp);
        if (has_slash) {
            if (is_virtual_device_dir(candidate)) {
                cur = candidate;
            } else if (resolve_component(cur, comp, true, resolved)) {
                cur.push_back('/');
                cur.append(resolved);
            } else {
                return KernelError::NoEnt;
            }
        } else {
            if (available_device.contains(candidate) || is_virtual_device_dir(candidate) ||
                resolve_component(cur, comp, false, resolved)) {
                return KernelError::Ok;
            }
            return KernelError::NoEnt;
        }
    }

    return KernelError::Ok;
}

KernelError SysFstat(KThread&, s32 fd, OrbisKernelStat* sb) {
    LOG_DEBUG(Kernel_Fs, "(PARTIAL) fd = {}", fd);
    if (sb == nullptr) {
        return KernelError::Fault;
    }
    auto* h = Common::Singleton<Core::FileSys::HandleTable>::Instance();
    auto* file = h->GetFile(fd);
    if (file == nullptr) {
        return KernelError::BadF;
    }
    std::memset(sb, 0, sizeof(OrbisKernelStat));

    switch (file->type) {
    case Core::FileSys::FileType::Blockpool:
    case Core::FileSys::FileType::Device: {
        s32 result = file->device->fstat(sb);
        if (result < 0) {
            return SceErrorToKernelError(result);
        }
        return KernelError::Ok;
    }
    case Core::FileSys::FileType::Regular: {
        const bool is_read_only = file->handle ? file->handle->IsReadOnly() : file->IsReadOnly();
        sb->st_mode = (is_read_only ? 0000555u : 0000666u) | 0100000u;
        sb->st_nlink = 1;
        sb->st_blksize = is_read_only ? 65536 : 32768;
        Core::FileSys::FileStat fst{};
        if (file->handle) {
            file->handle->Stat(fst);
        }
        if (fst.inode == 0) {
            return KernelError::Io;
        }
        sb->st_ino = fst.inode;
        sb->st_size = static_cast<s64>(fst.size);
        sb->st_blocks = (sb->st_size + 511) / 512;
        sb->st_mtim.tv_sec = fst.mtime_sec;
        sb->st_mtim.tv_nsec = fst.mtime_nsec;
        sb->st_atim.tv_sec = fst.atime_sec;
        sb->st_atim.tv_nsec = fst.atime_nsec;
        sb->st_ctim.tv_sec = fst.ctime_sec;
        sb->st_ctim.tv_nsec = fst.ctime_nsec;
        // TODO incomplete
        break;
    }
    case Core::FileSys::FileType::Directory: {
        s32 result = file->directory->fstat(sb);
        if (result < 0) {
            return SceErrorToKernelError(result);
        }
        sb->st_nlink = 2;
        return KernelError::Ok;
    }
    case Core::FileSys::FileType::Socket: {
        return Libraries::Net::KernelFstat(fd, sb) < 0 ? LastNetError() : KernelError::Ok;
    }
    case Core::FileSys::FileType::Equeue: {
        LOG_ERROR(Kernel_Fs, "(STUBBED) file type {}", magic_enum::enum_name(file->type.load()));
        break;
    }
    default:
        UNREACHABLE_MSG("{}", u32(file->type.load()));
    }
    return KernelError::Ok;
}

static SyscallResult PathconfInternal(s32 name) {
    switch (name) {
    case ORBIS_PC_LINK_MAX:
        return SyscallResult::Ok(static_cast<u64>(32767));
    case ORBIS_PC_MAX_CANON:
    case ORBIS_PC_MAX_INPUT:
    case ORBIS_PC_NAME_MAX:
        return SyscallResult::Ok(static_cast<u64>(255));
    case ORBIS_PC_PATH_MAX:
    case ORBIS_PC_SYMLINK_MAX:
        return SyscallResult::Ok(static_cast<u64>(1024));
    case ORBIS_PC_PIPE_BUF:
        return SyscallResult::Ok(static_cast<u64>(512));
    case ORBIS_PC_CHOWN_RESTRICTED:
    case ORBIS_PC_NO_TRUNC:
        return SyscallResult::Ok(static_cast<u64>(1));
    case ORBIS_PC_VDISABLE:
        return SyscallResult::Ok(static_cast<u64>(0xff));
    case ORBIS_PC_FILESIZEBITS:
        return SyscallResult::Ok(static_cast<u64>(64));
    case ORBIS_PC_ALLOC_SIZE_MIN:
    case ORBIS_PC_REC_INCR_XFER_SIZE:
    case ORBIS_PC_REC_MAX_XFER_SIZE:
    case ORBIS_PC_REC_MIN_XFER_SIZE:
    case ORBIS_PC_REC_XFER_ALIGN:
        return SyscallResult::Ok(static_cast<u64>(4096));
    case ORBIS_PC_MIN_HOLE_SIZE:
        return SyscallResult::Ok(static_cast<u64>(512));
    default:
        return SyscallResult::Err(KernelError::Inval);
    }
}

SyscallResult SysFpathconf(KThread&, s32 fd, s32 name) {
    auto* h = Common::Singleton<Core::FileSys::HandleTable>::Instance();
    auto* file = h->GetFile(fd);
    if (file == nullptr) {
        return SyscallResult::Err(KernelError::BadF);
    }
    return PathconfInternal(name);
}

SyscallResult SysPathconf(KThread&, const char* path, s32 name) {
    if (path == nullptr) {
        return SyscallResult::Err(KernelError::Fault);
    }
    if (path[0] == '\0') {
        return SyscallResult::Err(KernelError::NoEnt);
    }
    auto* mnt = Common::Singleton<Core::FileSys::MntPoints>::Instance();
    if (!mnt->Exists(path) && !mnt->GetMount(path)) {
        return SyscallResult::Err(KernelError::NoEnt);
    }
    return PathconfInternal(name);
}

static KernelError FillStatfs(const std::string& guest_path, OrbisKernelStatfs* buf) {
    auto* mnt = Common::Singleton<Core::FileSys::MntPoints>::Instance();
    const auto* mount = mnt->GetMount(guest_path);

    std::memset(buf, 0, sizeof(OrbisKernelStatfs));
    buf->f_version = 0x20030518;
    buf->f_type = 0;
    buf->f_flags = (mount && mount->read_only) ? 0x1 : 0;
    buf->f_bsize = 4096;
    buf->f_iosize = 65536;
    buf->f_blocks = 0x10000000ULL;
    buf->f_bfree = 0x8000000ULL;
    buf->f_bavail = 0x8000000LL;
    buf->f_files = 1000000ULL;
    buf->f_ffree = 500000LL;
    buf->f_namemax = 255;
    buf->f_owner = 0;
    buf->f_fsid[0] = 0x1337;
    buf->f_fsid[1] = 0x1337;

    if (mount && !mount->host_path.empty()) {
        std::error_code ec;
        const auto si = std::filesystem::space(mount->host_path, ec);
        if (!ec && si.capacity != static_cast<std::uintmax_t>(-1)) {
            buf->f_blocks = si.capacity / buf->f_bsize;
            buf->f_bfree = si.free / buf->f_bsize;
            buf->f_bavail = static_cast<s64>(si.available / buf->f_bsize);
        }
    }

    const char* fs_type =
        (guest_path.starts_with("/app0") || guest_path.starts_with("/addcont")) ? "pfs" : "ufs";
    std::strncpy(buf->f_fstypename, fs_type, sizeof(buf->f_fstypename) - 1);
    std::strncpy(buf->f_mntonname, mount ? mount->mount.c_str() : "/",
                 sizeof(buf->f_mntonname) - 1);
    std::strncpy(buf->f_mntfromname,
                 mount ? mount->host_path.generic_string().c_str() : "/dev/da0s1",
                 sizeof(buf->f_mntfromname) - 1);

    return KernelError::Ok;
}

KernelError SysFstatfs(KThread&, s32 fd, OrbisKernelStatfs* buf) {
    if (buf == nullptr) {
        return KernelError::Fault;
    }
    auto* h = Common::Singleton<Core::FileSys::HandleTable>::Instance();
    auto* file = h->GetFile(fd);
    if (file == nullptr) {
        return KernelError::BadF;
    }
    if (file->type == Core::FileSys::FileType::Socket) {
        return KernelError::BadF;
    }
    return FillStatfs(file->m_guest_name, buf);
}

KernelError SysStatfs(KThread&, const char* path, OrbisKernelStatfs* buf) {
    if (buf == nullptr || path == nullptr) {
        return KernelError::Fault;
    }
    if (path[0] == '\0') {
        return KernelError::NoEnt;
    }
    auto* mnt = Common::Singleton<Core::FileSys::MntPoints>::Instance();
    if (!mnt->Exists(path) && !mnt->GetMount(path)) {
        return KernelError::NoEnt;
    }
    return FillStatfs(path, buf);
}

KernelError SysFtruncate(KThread&, s32 fd, s64 length) {
    if (length < 0) {
        return KernelError::Inval;
    }
    if (HasKqueue(fd)) {
        return KernelError::Inval;
    }

    auto* h = Common::Singleton<Core::FileSys::HandleTable>::Instance();
    auto* file = h->GetFile(fd);

    if (file == nullptr) {
        return KernelError::BadF;
    }

    if (file->type == Core::FileSys::FileType::Device) {
        s32 result = file->device->ftruncate(length);
        if (result < 0) {
            return SceErrorToKernelError(result);
        }
        return KernelError::Ok;
    }

    if (file->type == Core::FileSys::FileType::Directory ||
        file->type == Core::FileSys::FileType::Socket ||
        file->type == Core::FileSys::FileType::Equeue ||
        (file->handle && file->handle->IsReadOnly())) {
        return KernelError::Inval;
    }

    if (file->m_host_name.empty()) {
        return KernelError::Acces;
    }
    auto* host = file->GetHostFile();
    if (host == nullptr) {
        return KernelError::RoFs;
    }
    if (!host->SetSize(length)) {
        return KernelError::Io;
    }
    return KernelError::Ok;
}

KernelError SysTruncate(KThread&, const char* path, s64 length) {
    if (!path) {
        return KernelError::Fault;
    }
    if (strlen(path) >= ORBIS_MAX_PATH) {
        return KernelError::NameTooLong;
    }
    if (length < 0) {
        return KernelError::Inval;
    }

    auto* mnt = Common::Singleton<Core::FileSys::MntPoints>::Instance();
    if (!mnt->Exists(path)) {
        return KernelError::NoEnt;
    }
    if (mnt->IsDirectory(path)) {
        return KernelError::IsDir;
    }

    bool ro = false;
    const auto host_path = mnt->GetHostPath(path, &ro);
    if (ro) {
        return KernelError::RoFs;
    }
    if (host_path.empty()) {
        return KernelError::NoEnt;
    }

    std::error_code ec;
    fs::resize_file(host_path, static_cast<u64>(length), ec);
    if (ec) {
        return NativeErrnoToKernelError(ec.value());
    }
    return KernelError::Ok;
}

KernelError SysChmod(KThread&, const char* path, u32 mode) {
    if (!path) {
        return KernelError::Fault;
    }
    if (strlen(path) >= ORBIS_MAX_PATH) {
        return KernelError::NameTooLong;
    }

    auto* mnt = Common::Singleton<Core::FileSys::MntPoints>::Instance();
    if (!mnt->Exists(path)) {
        return KernelError::NoEnt;
    }

    bool ro = false;
    const auto host_path = mnt->GetHostPath(path, &ro);
    if (ro) {
        return KernelError::RoFs;
    }
    if (host_path.empty()) {
        return KernelError::NoEnt;
    }

    std::error_code ec;
    const auto host_perms =
        static_cast<fs::perms>(mode & 07777) | fs::perms::owner_read | fs::perms::owner_write;
    fs::permissions(host_path, host_perms, ec);
    if (ec) {
        return NativeErrnoToKernelError(ec.value());
    }
    return KernelError::Ok;
}

KernelError SysFchmod(KThread&, s32 fd, u32 mode) {
    auto* h = Common::Singleton<Core::FileSys::HandleTable>::Instance();
    auto* file = h->GetFile(fd);
    if (file == nullptr) {
        return KernelError::BadF;
    }

    if (file->type != Core::FileSys::FileType::Regular &&
        file->type != Core::FileSys::FileType::Directory) {
        return KernelError::Inval;
    }

    auto* mnt = Common::Singleton<Core::FileSys::MntPoints>::Instance();
    const auto* mount = mnt->GetMount(file->m_guest_name);
    if (mount && mount->read_only) {
        return KernelError::RoFs;
    }

    if (file->m_host_name.empty()) {
        return KernelError::BadF;
    }

    std::error_code ec;
    const auto host_perms =
        static_cast<fs::perms>(mode & 07777) | fs::perms::owner_read | fs::perms::owner_write;
    fs::permissions(file->m_host_name, host_perms, ec);
    if (ec) {
        return NativeErrnoToKernelError(ec.value());
    }

    return KernelError::Ok;
}

KernelError SysUtimes(KThread&, const char* path, const KernelTimeval* times) {
    if (!path) {
        return KernelError::Fault;
    }
    if (strlen(path) >= ORBIS_MAX_PATH) {
        return KernelError::NameTooLong;
    }

    if (times) {
        if (times[0].tv_usec < 0 || times[0].tv_usec >= 1'000'000 || times[1].tv_usec < 0 ||
            times[1].tv_usec >= 1'000'000) {
            return KernelError::Inval;
        }
    }

    auto* mnt = Common::Singleton<Core::FileSys::MntPoints>::Instance();
    if (!mnt->Exists(path)) {
        return KernelError::NoEnt;
    }

    bool ro = false;
    const auto host_path = mnt->GetHostPath(path, &ro);
    if (ro) {
        return KernelError::RoFs;
    }
    if (host_path.empty()) {
        return KernelError::NoEnt;
    }

#ifdef _WIN32
    if (times) {
        struct __utimbuf64 ubuf;
        ubuf.actime = times[0].tv_sec;
        ubuf.modtime = times[1].tv_sec;
        if (_wutime64(host_path.c_str(), &ubuf) != 0) {
            return NativeErrnoToKernelError(errno);
        }
    } else {
        if (_wutime64(host_path.c_str(), nullptr) != 0) {
            return NativeErrnoToKernelError(errno);
        }
    }
#else
    if (times) {
        struct timeval tv[2];
        tv[0].tv_sec = static_cast<time_t>(times[0].tv_sec);
        tv[0].tv_usec = static_cast<suseconds_t>(times[0].tv_usec);
        tv[1].tv_sec = static_cast<time_t>(times[1].tv_sec);
        tv[1].tv_usec = static_cast<suseconds_t>(times[1].tv_usec);
        if (::utimes(host_path.c_str(), tv) != 0) {
            return NativeErrnoToKernelError(errno);
        }
    } else {
        if (::utimes(host_path.c_str(), nullptr) != 0) {
            return NativeErrnoToKernelError(errno);
        }
    }
#endif

    return KernelError::Ok;
}

KernelError SysFutimes(KThread&, s32 fd, const KernelTimeval* times) {
    if (times) {
        if (times[0].tv_usec < 0 || times[0].tv_usec >= 1'000'000 || times[1].tv_usec < 0 ||
            times[1].tv_usec >= 1'000'000) {
            return KernelError::Inval;
        }
    }

    auto* h = Common::Singleton<Core::FileSys::HandleTable>::Instance();
    auto* file = h->GetFile(fd);
    if (file == nullptr) {
        return KernelError::BadF;
    }

    if (file->type != Core::FileSys::FileType::Regular &&
        file->type != Core::FileSys::FileType::Directory) {
        return KernelError::Inval;
    }

    auto* mnt = Common::Singleton<Core::FileSys::MntPoints>::Instance();
    const auto* mount = mnt->GetMount(file->m_guest_name);
    if (mount && mount->read_only) {
        return KernelError::RoFs;
    }

    if (file->m_host_name.empty()) {
        return KernelError::BadF;
    }

#ifdef _WIN32
    if (times) {
        struct __utimbuf64 ubuf;
        ubuf.actime = times[0].tv_sec;
        ubuf.modtime = times[1].tv_sec;
        if (_wutime64(file->m_host_name.c_str(), &ubuf) != 0) {
            return NativeErrnoToKernelError(errno);
        }
    } else {
        if (_wutime64(file->m_host_name.c_str(), nullptr) != 0) {
            return NativeErrnoToKernelError(errno);
        }
    }
#else
    if (times) {
        struct timeval tv[2];
        tv[0].tv_sec = static_cast<time_t>(times[0].tv_sec);
        tv[0].tv_usec = static_cast<suseconds_t>(times[0].tv_usec);
        tv[1].tv_sec = static_cast<time_t>(times[1].tv_sec);
        tv[1].tv_usec = static_cast<suseconds_t>(times[1].tv_usec);
        if (::utimes(file->m_host_name.c_str(), tv) != 0) {
            return NativeErrnoToKernelError(errno);
        }
    } else {
        if (::utimes(file->m_host_name.c_str(), nullptr) != 0) {
            return NativeErrnoToKernelError(errno);
        }
    }
#endif

    return KernelError::Ok;
}

KernelError SysRename(KThread&, const char* from, const char* to) {
    if (from == nullptr || to == nullptr) {
        return KernelError::Fault;
    }
    if (from[0] == '\0' || to[0] == '\0') {
        return KernelError::NoEnt;
    }
    if (strlen(from) >= ORBIS_MAX_PATH || strlen(to) >= ORBIS_MAX_PATH) {
        return KernelError::NameTooLong;
    }
    auto* mnt = Common::Singleton<Core::FileSys::MntPoints>::Instance();
    bool ro = false;
    const auto src_path = mnt->GetHostPath(from, &ro);
    if (ro) {
        return KernelError::RoFs;
    }
    std::error_code ec;
    if (!fs::exists(src_path, ec)) {
        return KernelError::NoEnt;
    }
    const auto dst_path = mnt->GetHostPath(to, &ro);
    if (ro) {
        return KernelError::RoFs;
    }
    std::string dst_guest(to);
    while (dst_guest.length() > 1 && dst_guest.back() == '/') {
        dst_guest.pop_back();
    }
    const auto dst_parent = fs::path(dst_guest).parent_path().generic_string();
    if (!mnt->IsDirectory(dst_parent)) {
        return mnt->Exists(dst_parent) ? KernelError::NotDir : KernelError::NoEnt;
    }
    if (src_path == dst_path ||
        (fs::exists(dst_path, ec) && fs::equivalent(src_path, dst_path, ec))) {
        return KernelError::Ok;
    }
    const bool src_is_dir = fs::is_directory(src_path, ec);
    const bool dst_is_dir = fs::is_directory(dst_path, ec);

    if (src_is_dir) {
        // A directory can't be moved into itself.
        const auto rel = dst_path.lexically_relative(src_path);
        if (!rel.empty() && *rel.begin() != "..") {
            return KernelError::Inval;
        }
    }

    if (fs::exists(dst_path, ec)) {
        if (src_is_dir && !dst_is_dir) {
            return KernelError::NotDir;
        }
        if (!src_is_dir && dst_is_dir) {
            return KernelError::IsDir;
        }
        if (dst_is_dir && !fs::is_empty(dst_path, ec)) {
            return KernelError::NotEmpty;
        }
    }

    auto* h = Common::Singleton<Core::FileSys::HandleTable>::Instance();
    auto file = h->GetFile(src_path);
    Common::FS::FileAccessMode access_mode = Common::FS::FileAccessMode::ReadWrite;
    s64 file_pos = 0;
    if (file) {
        if (auto* host = file->GetHostFile()) {
            access_mode = host->GetAccessMode();
        }
        file_pos = file->Tell();
        file->handle.reset();
    }

    // Try atomic rename first
    fs::rename(src_path, dst_path, ec);
    if (ec) {
        // Fallback to copy + remove if atomic rename failed (e.g. cross-device)
        ec.clear();
        fs::copy(src_path, dst_path,
                 fs::copy_options::overwrite_existing | fs::copy_options::recursive, ec);
        if (ec) {
            if (file) {
                file->handle = mnt->Open(std::string_view(from), access_mode);
                if (file->handle && file_pos > 0) {
                    file->Seek(file_pos);
                }
            }
            return KernelError::Io;
        }
        fs::remove_all(src_path, ec);
    }

    if (file) {
        // Reopen through the mount stack at the destination guest path.
        file->handle = mnt->Open(std::string_view(to), access_mode);
        if (file->handle && file_pos > 0) {
            file->Seek(file_pos);
        }
        file->m_host_name = dst_path;
        file->m_guest_name = to;
    }

    mnt->InvalidateCache(from);
    mnt->InvalidateCache(to);

    return KernelError::Ok;
}

SyscallResult SysPreadv(KThread&, s32 fd, const OrbisKernelIovec* iov, s32 iovcnt, s64 offset) {
    if (const KernelError err = ValidateIov(iov, iovcnt); err != KernelError::Ok) {
        return SyscallResult::Err(err);
    }
    if (HasKqueue(fd)) {
        return SyscallResult::Err(KernelError::SPipe);
    }

    auto* h = Common::Singleton<Core::FileSys::HandleTable>::Instance();
    auto* file = h->GetFile(fd);
    if (file == nullptr) {
        return SyscallResult::Err(KernelError::BadF);
    }

    std::scoped_lock lk{file->m_mutex};
    if (file->type == Core::FileSys::FileType::Socket ||
        file->type == Core::FileSys::FileType::Equeue) {
        return SyscallResult::Err(KernelError::SPipe);
    }
    if (file->type == Core::FileSys::FileType::Device) {
        s64 result = file->device->preadv(iov, iovcnt, offset);
        if (result < 0) {
            return SyscallResult::Err(SceErrorToKernelError(static_cast<s32>(result)));
        }
        return SyscallResult::Ok(static_cast<u64>(result));
    }
    if (offset < 0) {
        return SyscallResult::Err(KernelError::Inval);
    }
    if (file->type == Core::FileSys::FileType::Directory) {
        s64 result = file->directory->preadv(iov, iovcnt, offset);
        if (result < 0) {
            return SyscallResult::Err(SceErrorToKernelError(static_cast<s32>(result)));
        }
        return SyscallResult::Ok(static_cast<u64>(result));
    }

    if (file->IsWriteOnly()) {
        return SyscallResult::Err(KernelError::BadF);
    }

    const s64 pos = file->Tell();
    SCOPE_EXIT {
        file->Seek(pos);
    };
    if (!file->Seek(offset)) {
        return SyscallResult::Err(KernelError::Io);
    }
    s64 total_read = 0;
    for (s32 i = 0; i < iovcnt; i++) {
        if (iov[i].iov_len == 0) {
            continue;
        }
        if (iov[i].iov_base == nullptr) {
            return SyscallResult::Err(KernelError::Fault);
        }
        s64 bytes = ReadFile(file, iov[i].iov_base, iov[i].iov_len);
        if (bytes < 0) {
            if (total_read > 0) {
                return SyscallResult::Ok(static_cast<u64>(total_read));
            }
            return SyscallResult::Err(KernelError::Io);
        }
        total_read += bytes;
        if (static_cast<u64>(bytes) < iov[i].iov_len) {
            break;
        }
    }
    return SyscallResult::Ok(static_cast<u64>(total_read));
}

SyscallResult SysPread(KThread& td, s32 fd, void* buf, u64 nbytes, s64 offset) {
    if (nbytes >= 0x80000000ULL) {
        return SyscallResult::Err(KernelError::Inval);
    }
    if (nbytes > 0 && buf == nullptr) {
        return SyscallResult::Err(KernelError::Fault);
    }
    const OrbisKernelIovec iovec{buf, nbytes};
    return SysPreadv(td, fd, &iovec, 1, offset);
}

KernelError SysFsync(KThread&, s32 fd) {
    auto* h = Common::Singleton<Core::FileSys::HandleTable>::Instance();
    auto* file = h->GetFile(fd);
    if (file == nullptr) {
        return KernelError::BadF;
    }

    std::scoped_lock lk{file->m_mutex};
    if (file->type == Core::FileSys::FileType::Device) {
        s32 result = file->device->fsync();
        if (result < 0) {
            return SceErrorToKernelError(result);
        }
        return KernelError::Ok;
    }
    file->Flush();
    return KernelError::Ok;
}

KernelError SysFdatasync(KThread& td, s32 fd) {
    return SysFsync(td, fd);
}

void SysSync(KThread&) {
    LOG_DEBUG(Kernel_Fs, "(STUBBED) called");
}

KernelError SysFlock(KThread&, s32 fd, s32 operation) {
    LOG_TRACE(Kernel_Fs, "fd = {}, operation = {:#x}", fd, operation);

    if (HasKqueue(fd)) {
        return KernelError::OpNotSupp;
    }

    auto* h = Common::Singleton<Core::FileSys::HandleTable>::Instance();
    auto* file = h->GetFile(fd);
    if (file == nullptr) {
        return KernelError::BadF;
    }

    if (file->type == Core::FileSys::FileType::Socket ||
        file->type == Core::FileSys::FileType::Equeue) {
        return KernelError::OpNotSupp;
    }

    constexpr s32 valid_mask =
        ORBIS_KERNEL_LOCK_SH | ORBIS_KERNEL_LOCK_EX | ORBIS_KERNEL_LOCK_NB | ORBIS_KERNEL_LOCK_UN;
    if ((operation & ~valid_mask) != 0) {
        return KernelError::Inval;
    }

    const s32 lock_op =
        operation & (ORBIS_KERNEL_LOCK_SH | ORBIS_KERNEL_LOCK_EX | ORBIS_KERNEL_LOCK_UN);
    if (lock_op != ORBIS_KERNEL_LOCK_SH && lock_op != ORBIS_KERNEL_LOCK_EX &&
        lock_op != ORBIS_KERNEL_LOCK_UN) {
        return KernelError::Inval;
    }

    const bool non_blocking = (operation & ORBIS_KERNEL_LOCK_NB) != 0;
    const FlockKey key = GetFileLockKey(file);

    std::shared_ptr<FlockState> state;
    {
        std::scoped_lock lock{g_flock_map_mtx};
        auto it = g_flock_states.find(key);
        if (it == g_flock_states.end()) {
            if (lock_op == ORBIS_KERNEL_LOCK_UN) {
                return KernelError::Ok;
            }
            state = std::make_shared<FlockState>();
            g_flock_states.emplace(key, state);
        } else {
            state = it->second;
        }
    }

    std::unique_lock lock{state->mtx};
    if (!file->is_opened) {
        return KernelError::BadF;
    }

    switch (lock_op) {
    case ORBIS_KERNEL_LOCK_EX: {
        // If this descriptor already holds exclusive lock, idempotent success.
        if (state->is_exclusive && state->exclusive_owner == file) {
            return KernelError::Ok;
        }

        auto can_acquire = [&]() {
            if (!file->is_opened) {
                return true;
            }
            if (state->is_exclusive) {
                return false;
            }
            if (state->shared_holders.empty()) {
                return true;
            }
            // Allow atomic upgrade if this descriptor is the sole shared lock holder.
            if (state->shared_holders.size() == 1 && state->shared_holders.contains(file)) {
                return true;
            }
            return false;
        };

        if (!can_acquire()) {
            if (non_blocking) {
                                LOG_TRACE(Kernel_Fs, "flock: fd = {} LOCK_EX would block", fd);
                return KernelError::WouldBlock;
            }
            state->total_waiters++;
            state->cv.wait(lock, can_acquire);
            state->total_waiters--;
        }

        if (!file->is_opened) {
            return KernelError::BadF;
        }

        state->shared_holders.erase(file);
        state->is_exclusive = true;
        state->exclusive_owner = file;
        return KernelError::Ok;
    }

    case ORBIS_KERNEL_LOCK_SH: {
        // If this descriptor holds exclusive lock, downgrade to shared.
        if (state->is_exclusive && state->exclusive_owner == file) {
            state->is_exclusive = false;
            state->exclusive_owner = nullptr;
            state->shared_holders[file] = 1;
            state->cv.notify_all();
            return KernelError::Ok;
        }

        auto can_acquire = [&]() { return !file->is_opened || !state->is_exclusive; };

        if (!can_acquire()) {
            if (non_blocking) {
                                LOG_TRACE(Kernel_Fs, "flock: fd = {} LOCK_SH would block", fd);
                return KernelError::WouldBlock;
            }
            state->total_waiters++;
            state->cv.wait(lock, can_acquire);
            state->total_waiters--;
        }

        if (!file->is_opened) {
            return KernelError::BadF;
        }

        state->shared_holders[file]++;
        return KernelError::Ok;
    }

    case ORBIS_KERNEL_LOCK_UN: {
        bool changed = false;
        if (state->is_exclusive && state->exclusive_owner == file) {
            state->is_exclusive = false;
            state->exclusive_owner = nullptr;
            changed = true;
        }
        if (state->shared_holders.erase(file) > 0) {
            changed = true;
        }
        if (changed) {
            state->cv.notify_all();
        }
        if (!state->is_exclusive && state->shared_holders.empty() && state->total_waiters == 0) {
            std::scoped_lock map_lock{g_flock_map_mtx};
            if (!state->is_exclusive && state->shared_holders.empty() &&
                state->total_waiters == 0) {
                g_flock_states.erase(key);
            }
        }
        return KernelError::Ok;
    }

    default:
        return KernelError::Inval;
    }
}

static SyscallResult GetDents(s32 fd, char* buf, u64 nbytes, s64* basep) {
    if (nbytes > 0x7fffffffULL || nbytes < 512) {
        return SyscallResult::Err(KernelError::Inval);
    }
    if (buf == nullptr) {
        return SyscallResult::Err(KernelError::Fault);
    }
    if (HasKqueue(fd)) {
        return SyscallResult::Err(KernelError::BadF);
    }
    auto* h = Common::Singleton<Core::FileSys::HandleTable>::Instance();
    auto* file = h->GetFile(fd);
    if (file == nullptr) {
        return SyscallResult::Err(KernelError::BadF);
    }
    if (file->IsWriteOnly()) {
        return SyscallResult::Err(KernelError::BadF);
    }

    switch (file->type) {
    case Core::FileSys::FileType::Directory: {
        s64 result = file->directory->getdents(buf, nbytes, basep);
        if (result < 0) {
            return SyscallResult::Err(SceErrorToKernelError(static_cast<s32>(result)));
        }
        return SyscallResult::Ok(static_cast<u64>(result));
    }
    case Core::FileSys::FileType::Device: {
        s64 result = file->device->getdents(buf, nbytes, basep);
        if (result < 0) {
            return SyscallResult::Err(SceErrorToKernelError(static_cast<s32>(result)));
        }
        return SyscallResult::Ok(static_cast<u64>(result));
    }
    default: {
        // Not directory or device
        return SyscallResult::Err(KernelError::NotDir);
    }
    }
}

SyscallResult SysGetdents(KThread&, s32 fd, char* buf, u64 nbytes) {
    return GetDents(fd, buf, nbytes, nullptr);
}

SyscallResult SysGetdirentries(KThread&, s32 fd, char* buf, u64 nbytes, s64* basep) {
    return GetDents(fd, buf, nbytes, basep);
}

SyscallResult SysPwritev(KThread&, s32 fd, const OrbisKernelIovec* iov, s32 iovcnt, s64 offset) {
    if (const KernelError err = ValidateIov(iov, iovcnt); err != KernelError::Ok) {
        return SyscallResult::Err(err);
    }
    if (HasKqueue(fd)) {
        return SyscallResult::Err(KernelError::SPipe);
    }

    auto* h = Common::Singleton<Core::FileSys::HandleTable>::Instance();
    auto* file = h->GetFile(fd);
    if (file == nullptr) {
        return SyscallResult::Err(KernelError::BadF);
    }

    std::scoped_lock lk{file->m_mutex};
    if (file->type == Core::FileSys::FileType::Socket ||
        file->type == Core::FileSys::FileType::Equeue) {
        return SyscallResult::Err(KernelError::SPipe);
    }
    if (file->type == Core::FileSys::FileType::Device) {
        s64 result = file->device->pwritev(iov, iovcnt, offset);
        if (result < 0) {
            return SyscallResult::Err(SceErrorToKernelError(static_cast<s32>(result)));
        }
        return SyscallResult::Ok(static_cast<u64>(result));
    }
    if (offset < 0) {
        return SyscallResult::Err(KernelError::Inval);
    }
    if (file->type == Core::FileSys::FileType::Directory) {
        return SyscallResult::Err(KernelError::IsDir);
    }

    if (file->IsReadOnly()) {
        return SyscallResult::Err(KernelError::BadF);
    }

    const s64 pos = file->Tell();
    SCOPE_EXIT {
        file->Seek(pos);
    };
    // With O_APPEND the offset is ignored, as on FreeBSD.
    if (!file->Seek(offset) || !SeekToEndIfAppend(file)) {
        return SyscallResult::Err(KernelError::Io);
    }
    s64 total_written = 0;
    for (s32 i = 0; i < iovcnt; i++) {
        if (iov[i].iov_len == 0) {
            continue;
        }
        if (iov[i].iov_base == nullptr) {
            return SyscallResult::Err(KernelError::Fault);
        }
        s64 bytes = file->Write(iov[i].iov_base, iov[i].iov_len);
        if (bytes < 0) {
            if (total_written > 0) {
                return SyscallResult::Ok(static_cast<u64>(total_written));
            }
            return SyscallResult::Err(KernelError::Io);
        }
        total_written += bytes;
        if (static_cast<u64>(bytes) < iov[i].iov_len) {
            break;
        }
    }
    return SyscallResult::Ok(static_cast<u64>(total_written));
}

SyscallResult SysPwrite(KThread& td, s32 fd, const void* buf, u64 nbytes, s64 offset) {
    if (nbytes >= 0x80000000ULL) {
        return SyscallResult::Err(KernelError::Inval);
    }
    if (nbytes > 0 && buf == nullptr) {
        return SyscallResult::Err(KernelError::Fault);
    }
    const OrbisKernelIovec iovec{const_cast<void*>(buf), nbytes};
    return SysPwritev(td, fd, &iovec, 1, offset);
}

KernelError SysUnlink(KThread&, const char* path) {
    if (path == nullptr) {
        return KernelError::Fault;
    }
    if (strlen(path) >= ORBIS_MAX_PATH) {
        return KernelError::NameTooLong;
    }

    auto* h = Common::Singleton<Core::FileSys::HandleTable>::Instance();
    auto* mnt = Common::Singleton<Core::FileSys::MntPoints>::Instance();

    if (!mnt->Exists(path)) {
        return KernelError::NoEnt;
    }

    bool ro = false;
    const auto host_path = mnt->GetHostPath(path, &ro);
    if (host_path.empty()) {
        return KernelError::NoEnt;
    }

    if (ro) {
        return KernelError::RoFs;
    }

    if (fs::is_directory(host_path)) {
        return KernelError::Perm;
    }

    auto* file = h->GetFile(host_path);
    if (file == nullptr) {
        std::error_code ec;
        if (!fs::remove(host_path, ec) && ec) {
            return KernelError::NoEnt;
        }
    } else if (auto* host = file->GetHostFile()) {
        host->Unlink();
    }

    mnt->InvalidateCache(path);

    LOG_INFO(Kernel_Fs, "Unlinked {}", path);
    return KernelError::Ok;
}

namespace {

constexpr s32 kKernelFdSetSize = 1024;

bool GuestFdIsSet(const KernelFdSet* set, s32 fd) {
    return set != nullptr && (set->bits[fd / 64] >> (fd % 64) & 1) != 0;
}

void KernelFdSetBit(KernelFdSet* set, s32 fd) {
    set->bits[fd / 64] |= 1ull << (fd % 64);
}

} // namespace

SyscallResult SysSelect(KThread&, s32 nfds, KernelFdSet* readfds, KernelFdSet* writefds, KernelFdSet* exceptfds, KernelTimeval* timeout) {
    LOG_DEBUG(Kernel_Fs, "nfds = {}, readfds = {}, writefds = {}, exceptfds = {}, timeout = {}",
              nfds, fmt::ptr(readfds), fmt::ptr(writefds), fmt::ptr(exceptfds), fmt::ptr(timeout));
    if (nfds < 0 || nfds > kKernelFdSetSize) {
        return SyscallResult::Err(KernelError::Inval);
    }
    s64 timeout_us = -1; // no limit
    if (timeout != nullptr) {
        if (timeout->tv_sec < 0 || timeout->tv_usec < 0 || timeout->tv_usec >= 1'000'000) {
            return SyscallResult::Err(KernelError::Inval);
        }
        timeout_us = timeout->tv_sec > (INT64_MAX / 1'000'000 - 1)
                         ? INT64_MAX
                         : timeout->tv_sec * 1'000'000 + timeout->tv_usec;
    }

    auto* h = Common::Singleton<Core::FileSys::HandleTable>::Instance();
    KernelFdSet read_ready{}, write_ready{}, except_ready{};
    s32 ready = 0;
    std::vector<Core::Net::SelectEntry> sockets;
    for (s32 i = 0; i < nfds; ++i) {
        const bool want_read = GuestFdIsSet(readfds, i);
        const bool want_write = GuestFdIsSet(writefds, i);
        const bool want_except = GuestFdIsSet(exceptfds, i);
        if (!want_read && !want_write && !want_except) {
            continue;
        }
        auto* file = h->GetFile(i);
        if (!file || !file->is_opened ||
            (file->type == Core::FileSys::FileType::Regular && !file->IsBackendOpen())) {
            LOG_ERROR(Kernel_Fs, "posix_select: fd {} is null, closed or invalid", i);
            return SyscallResult::Err(KernelError::BadF);
        }
        if (file->type == Core::FileSys::FileType::Socket) {
            const u32 interest =
                (want_read ? Core::Net::Host::EvIn : 0u) |
                (want_write ? Core::Net::Host::EvOut : 0u) |
                (want_except ? (Core::Net::Host::EvErr | Core::Net::Host::EvHup) : 0u);
            if (interest != 0) {
                sockets.push_back({i, interest, 0});
            }
            continue;
        }
        // Non-socket file descriptors (regular files, directories, character devices)
        // are always considered immediately ready without blocking under POSIX.
        if (want_read) {
            KernelFdSetBit(&read_ready, i);
            ++ready;
        }
        if (want_write) {
            KernelFdSetBit(&write_ready, i);
            ++ready;
        }
    }

    if (ready > 0) {
        timeout_us = 0;
    }
    if (!sockets.empty()) {
        const s64 n = Libraries::Net::KernelSelect(sockets, timeout_us);
        if (n < 0) {
            return SyscallResult::Err(LastNetError());
        }
        ready += static_cast<s32>(n);
    } else if (ready == 0 && timeout_us != 0) {
        if (timeout_us > 0) {
            std::this_thread::sleep_for(std::chrono::microseconds{timeout_us});
        } else {
            // timeout_us < 0 with no sockets to poll. Yield briefly to prevent thread deadlock
            // and starvation while maintaining heartbeats for watchdog threads.
            std::this_thread::sleep_for(std::chrono::milliseconds{10});
        }
    }

    for (const auto& e : sockets) {
        if (e.ready & Core::Net::Host::EvIn) {
            KernelFdSetBit(&read_ready, e.id);
        }
        if (e.ready & Core::Net::Host::EvOut) {
            KernelFdSetBit(&write_ready, e.id);
        }
        if (e.ready & (Core::Net::Host::EvErr | Core::Net::Host::EvHup)) {
            KernelFdSetBit(&except_ready, e.id);
        }
    }
    if (readfds) {
        *readfds = read_ready;
    }
    if (writefds) {
        *writefds = write_ready;
    }
    if (exceptfds) {
        *exceptfds = except_ready;
    }
    return SyscallResult::Ok(static_cast<u64>(ready));
}

} // namespace Core
