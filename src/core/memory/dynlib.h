// SPDX-FileCopyrightText: Copyright 2024 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <array>
#include <atomic>
#include <filesystem>
#include <memory>
#include <mutex>
#include <string>
#include <utility>
#include <vector>

#include "common/arch.h"
#include "common/sx_lock.h"
#include "core/emulator_settings.h"
#include "core/libraries/kernel/threads.h"
#include "core/libraries/libs.h"
#include "core/loader/elf.h"
#include "core/memory/queue.h"
#include "core/memory/thr.h"
#include "core/memory/refcount.h"

namespace Core {

inline constexpr u16 RtldFlagsMainProgram = 0x1;
inline constexpr u16 RtldFlagsInitList = 0x10;
inline constexpr u16 RtldFlagsDagInited = 0x40;
inline constexpr u16 RtldFlagsSystem = 0x100;
inline constexpr u16 RtldFlagsAppModule = 0x400;
inline constexpr u16 RtldFlagsJumpSlotsDone = 0x800;
inline constexpr u16 RtldFlagsOnFiniList = 0x1000;
inline constexpr u32 DynlibsInfoHideSegments = 0x1;
inline constexpr u32 DynlibsInfoHideInfoEx = 0x2;

struct Tcb;
class MemoryManager;
struct Proc;

struct OrbisKernelMemParam {
    u64 size;
    u64* extended_page_table;
    u64* flexible_memory_size;
    u8* extended_memory_1;
    u64* extended_gpu_page_table;
    u8* extended_memory_2;
    u64* extended_cpu_page_table;
};
static_assert(sizeof(OrbisKernelMemParam) == 0x38);

struct OrbisProcParam {
    u64 size;
    u32 magic;
    u32 entry_count;
    u64 sdk_version;
    char* process_name;
    char* main_thread_name;
    u32* main_thread_prio;
    u32* main_thread_stack_size;
    void* libc_param;
    OrbisKernelMemParam* mem_param;
    void* fs_param;
    u32* process_preload_enable;
    u64 unknown1;
};

using ExitFunc = PS4_SYSV_ABI void (*)();

struct HeapAPI {
    PS4_SYSV_ABI void* (*heap_malloc)(u64);
    PS4_SYSV_ABI void (*heap_free)(void*);
    PS4_SYSV_ABI void* (*heap_calloc)(u64, u64);
    PS4_SYSV_ABI void* (*heap_realloc)(void*, u64);
    PS4_SYSV_ABI void* (*heap_memalign)(u64, u64);
    PS4_SYSV_ABI s32 (*heap_posix_memalign)(void**, u64, u64);
    PS4_SYSV_ABI s32 (*heap_reallocalign)(void*, u64, u64);
    PS4_SYSV_ABI s32 (*heap_malloc_stats)(void*);
    PS4_SYSV_ABI s32 (*heap_malloc_stats_fast)(void*);
    PS4_SYSV_ABI u64 (*heap_malloc_usable_size)(void*);
};

using AppHeapAPI = HeapAPI*;

static constexpr size_t SCE_DBG_MAX_NAME_LENGTH = 256;
static constexpr size_t SCE_DBG_MAX_SEGMENTS = 4;
static constexpr size_t SCE_DBG_NUM_FINGERPRINT = 20;

struct OrbisKernelModuleSegmentInfo {
    VAddr address;
    s32 size;
    s32 prot;
};

struct OrbisKernelModuleInfo {
    u64 st_size = sizeof(OrbisKernelModuleInfo);
    std::array<char, SCE_DBG_MAX_NAME_LENGTH> name;
    std::array<OrbisKernelModuleSegmentInfo, SCE_DBG_MAX_SEGMENTS> segments;
    u32 num_segments;
    std::array<u8, SCE_DBG_NUM_FINGERPRINT> fingerprint;
};
static_assert(sizeof(OrbisKernelModuleInfo) == 0x160);

struct OrbisKernelModuleInfoEx {
    u64 st_size = sizeof(OrbisKernelModuleInfoEx);
    std::array<char, SCE_DBG_MAX_NAME_LENGTH> name;
    s32 id;
    u32 tls_index;
    VAddr tls_init_addr;
    u32 tls_init_size;
    u32 tls_size;
    u32 tls_offset;
    u32 tls_align;
    VAddr init_proc_addr;
    VAddr fini_proc_addr;
    u64 reserved1;
    u64 reserved2;
    VAddr eh_frame_hdr_addr;
    VAddr eh_frame_addr;
    u32 eh_frame_hdr_size;
    u32 eh_frame_size;
    std::array<OrbisKernelModuleSegmentInfo, SCE_DBG_MAX_SEGMENTS> segments;
    u32 segment_count;
    u32 ref_count;
};
static_assert(sizeof(OrbisKernelModuleInfoEx) == 0x1a8);

struct LibraryInfo;

struct LibraryEntry : StailqEntry<LibraryEntry> {
    u32 name_offset{};
    u16 version{};
    u16 id{};
    u16 attr{};
    bool exported{};
};

struct ObjListEntry : StailqEntry<ObjListEntry> {
    LibraryInfo* obj{};
};

struct NeededEntry : StailqEntry<NeededEntry> {
    LibraryInfo* obj{};
    std::string_view name;
};

struct NameEntry : StailqEntry<NameEntry> {
    std::string name;
};

struct ThreadLocalImage {
    u32 align;
    u32 image_size;
    u32 offset;
    u32 modid;
    VAddr image_virtual_addr;
    u32 init_image_size;
};

struct RelData {
    const void* hash_table = nullptr;
    u64 hash_table_size = 0;
    u32 nbuckets{};
    u32 nchains{};

    const char* str_table = nullptr;
    u64 str_table_size = 0;

    const elf_symbol* symbol_table = nullptr;
    u64 symbol_table_total_size = 0;
    u64 symbol_table_entries_size = 0;

    u64 pltgot_virtual_addr = 0;
    u64 init_array_virtual_addr = 0;
    u64 fini_array_virtual_addr = 0;
    u64 preinit_array_virtual_addr = 0;
    u64 init_array_size = 0;
    u64 fini_array_size = 0;
    u64 preinit_array_size = 0;

    const elf_relocation* jmp_relocation_table = nullptr;
    u64 jmp_relocation_table_size = 0;
    s64 jmp_relocation_type = 0;

    const elf_relocation* relocation_table = nullptr;
    u64 relocation_table_size = 0;
    u64 relocation_table_entries_size = 0;

    u64 debug = 0;
    u64 textrel = 0;
    u64 flags = 0;

    std::string original_filename;
    std::string soname;
};

class MemoryManager;

struct LibraryInfo {
    ~LibraryInfo();

    VAddr GetRelocBase() const noexcept {
        return relocbase;
    }

    VAddr GetEntryAddr() const noexcept {
        return relocbase + elf.GetElfEntry();
    }

    bool IsValid() const noexcept {
        return image_base != 0;
    }

    bool IsSystemLib() const {
        return (rtld_flags & RtldFlagsSystem) != 0;
    }

    void SetReloBit(u32 index) {
        relo_bits_process[index / 64] |= u64{1} << (index % 64);
    }

    void ClearReloBit(u32 index) {
        relo_bits_process[index / 64] &= ~(u64{1} << (index % 64));
    }

    bool TestReloBit(u32 index) const {
        return (relo_bits_process[index / 64] >> (index % 64)) & 1;
    }

    std::string_view ObjGetStr(u64 offset) const;

    const LibraryEntry* GetSubModule(u16 id) const;
    const LibraryEntry* GetSubLib(u16 id) const;

    LibraryInfo* next{};
    Core::MemoryManager* memory{};
    std::filesystem::path lib_path;
    std::string name;
    Loader::Elf elf;
    s32 id{};
    VAddr image_base{};
    u64 mapsize{};
    VAddr relocbase{};
    VAddr mapbase{};
    u64 text_size{};
    VAddr data_addr{};
    u64 data_size{};
    u32 ref_count{};
    u16 rtld_flags{};
    bool started{};
    bool is_hle{};
    VAddr hle_metadata_addr{};
    u64 hle_metadata_size{};
    Libraries::HleModuleInit hle_dt_init{};
    Libraries::HleProcessEntry hle_process_entry{};
    const Libraries::HleModuleDefinition* hle_definition{};
    VAddr proc_param_virtual_addr{};
    u64 proc_param_size{};
    VAddr module_param_virtual_addr{};
    u64 module_param_size{};
    std::string interpreter_path{};
    std::string comment{};
    VAddr eh_frame_hdr_addr{};
    VAddr eh_frame_addr{};
    u32 eh_frame_hdr_size{};
    u32 eh_frame_size{};
    VAddr init_proc_addr{};
    VAddr fini_proc_addr{};
    RelData rel_data{};
    std::vector<u8> dynamic;
    std::vector<u8> sce_dynlib_data;
    ThreadLocalImage tls{};
    VAddr relro_addr{};
    u64 relro_size{};
    OrbisKernelModuleInfo info{};
    std::vector<u64> relo_bits_process;
    Stailq<NeededEntry> needed;
    Stailq<NameEntry> names;
    Stailq<LibraryEntry> lib_table;
    Stailq<LibraryEntry> lib_modules;
    Stailq<ObjListEntry> dagmembers;
    Stailq<ObjListEntry> dldags;
};

struct ExecImageParams {
    Core::MemoryManager* memory{};
    std::filesystem::path lib_path;
    std::string name;
    Loader::Elf elf;
    VAddr image_base{};
    u64 mapsize{};
    VAddr relocbase{};
    VAddr mapbase{};
    u64 text_size{};
    VAddr data_addr{};
    u64 data_size{};
    VAddr proc_param_virtual_addr{};
    u64 proc_param_size{};
    VAddr module_param_virtual_addr{};
    u64 module_param_size{};
    std::string interpreter_path;
    VAddr eh_frame_hdr_addr{};
    u32 eh_frame_hdr_size{};
    ThreadLocalImage tls{};
    VAddr relro_addr{};
    u64 relro_size{};
    OrbisKernelModuleInfo info{};
};

KernelError AcquirePerFileInfoObj(LibraryInfo& obj);
KernelError DigestDynamic(LibraryInfo& obj);

struct SymDef;
struct SymLook;
struct DoneList;
struct RelocationWrite;

struct DynlibsInfo {
private:
    static void ObjFree(LibraryInfo* obj);

    struct ObjDeleter {
        void operator()(LibraryInfo* obj) const {
            ObjFree(obj);
        }
    };

    using PendingObject = std::unique_ptr<LibraryInfo, ObjDeleter>;

public:
    DynlibsInfo();
    ~DynlibsInfo();
    DynlibsInfo(const DynlibsInfo&) = delete;
    DynlibsInfo& operator=(const DynlibsInfo&) = delete;

    KernelError LoadRelocate(bool startup = false);
    KernelError LoadHleModule(const Libraries::HleModuleDefinition& definition, LibraryInfo*& object,
                              bool& needs_init, u32 flags);
    KernelError BindHleModuleImports(const Libraries::HleModuleDefinition& definition);
    KernelError LoadPrx(const std::filesystem::path& path, LibraryInfo*& obj, bool& needs_init,
                        u32 flags);
    KernelError UnloadPrx(s32 handle);
    LibraryInfo* GetLibByAddr(VAddr address, u32 segment_flags);
    LibraryInfo* FindObjByHandle(s32 handle);
    void* Dlsym(s32 handle, std::string_view name, bool encoded = false);
    void SetHeapApi(void* funcs[]);
    void DebugDump();
    void DiscardExecObject();
    void AbortExec();
    KernelError ProcInitializeStep1(ExecImageParams& image, LibraryInfo*& object);
    KernelError ProcInitializeStep2();
    void CopyExecutableSdkVersion();
    KernelError ProcInitializeStep3(const Libraries::HleModuleRegistry& hle_modules,
                                    VAddr& entry_addr);

    MemoryManager* p_vmspace;
    Common::SxLock sx_bind;
    LibraryInfo* libprogram{};
    LibraryInfo* libkernel{};
    LibraryInfo* libc_internal{};
    PendingObject pending_exec;
    elf_symbol sym_zero{};
    u32 obj_count{};
    s32 next_handle{1};
    u32 sdk_version{};
    Stailq<LibraryInfo> objects;
    Stailq<ObjListEntry> list_main;
    Stailq<ObjListEntry> list_global;
    std::vector<LibraryInfo*> tls_objects;
    u32 tls_generation{1};
    u32 tls_max{};
    size_t tls_static_space{};
    u64 tls_last_offset{};
    u64 tls_last_size{};
    size_t tls_static_size{};
    u32 bits{};
    AppHeapAPI heap_api{};

private:
    static void InitDag(LibraryInfo& root, u32 object_count);
    static void RefDag(LibraryInfo& root);
    static void UnrefDag(LibraryInfo& root);
    static void SetLoadPrxFlags(LibraryInfo& object, u32 flags);
    bool LookupHleImportSymbol(std::string_view nid, std::string_view library,
                               std::string_view module, u16 version, u8 symbol_type,
                               VAddr& out_addr);
    static bool ParseMangledSymbol(const LibraryInfo& obj, std::string_view name,
                                   std::string_view& nid, std::string_view& library,
                                   std::string_view& module);
    s32 AllocHandle();
    KernelError RelocateObject(LibraryInfo* root, bool rollback = false);
    KernelError ChangeRelroProtectionAll(MemoryProt protection);
    KernelError RelocateOneObject(LibraryInfo& obj, bool relocate_jmp_slots,
                                  std::vector<RelocationWrite>* undo);
    KernelError RelocEntry(LibraryInfo& object, const elf_relocation& rela, u32 index,
                           std::vector<RelocationWrite>* undo, const SymDef* resolved = nullptr);
    KernelError RelocJmpSlot(LibraryInfo& object, u32 index, bool from_fault,
                             std::vector<RelocationWrite>* undo = nullptr);
    void LoadNeededSharedObjects(LibraryInfo& root);
    void* DoDlsym(LibraryInfo& object, std::string_view name, bool encoded,
                  std::string_view libname = {});
    bool ResolveStub(std::string_view name, Libraries::HleExportType sym_type, LibraryInfo& object,
                     u64& address, bool allow_stub);
    LibraryInfo* FindObjByHandleLocked(s32 handle) const;
    LibraryInfo* FindObjByPath(const std::filesystem::path& path) const;
    PendingObject ObjNew(const std::filesystem::path& path);
    LibraryInfo* LinkObject(PendingObject obj);
    void UnlinkObject(LibraryInfo& obj);
    void UnloadObject(LibraryInfo& obj);
    KernelError UnloadPrxLocked(LibraryInfo& root);
    bool UnlinkNonPltRelocEach(LibraryInfo& obj, const LibraryInfo& root);
    bool UnlinkPltRelocEach(LibraryInfo& obj, const LibraryInfo& root);
    LibraryInfo* DoLoadObject(const std::filesystem::path& requested_path,
                              const std::filesystem::path& resolved_path, KernelError& error,
                              bool wire = false);
    LibraryInfo* PreloadPrxModules(const std::filesystem::path& requested_path, LibraryInfo* caller,
                                   u32 flags, bool relative, KernelError& error);
    KernelError AssignStaticTls(LibraryInfo& object);
    LibraryInfo* CreateHleModule(const Libraries::HleModuleDefinition& definition,
                                 KernelError& error);
    KernelError BindHleImports(const Libraries::HleModuleDefinition* definition);
    KernelError RelocNonPlt(LibraryInfo& obj, std::vector<RelocationWrite>* undo);
    KernelError RelocJmpSlots(LibraryInfo& obj, std::vector<RelocationWrite>* undo);
    bool SymLookGlobal(SymLook& req, DoneList& done);
    SymDef SymLookDefault(SymLook& req);
    SymDef FindSymDef(LibraryInfo& obj, const elf_symbol& ref, std::string_view name, bool in_plt);
    KernelError RelocateTextOrDataSegment(const LibraryInfo& obj, const void* src, VAddr dst,
                                          size_t size) const;
    bool ResolveLazyPlt(void* context);
    void LoadCustomModules();
};

struct KernelAppInfo {
    s32 app_id{};
    s32 mmap_flags{};
    s32 attribute_exe{};
    s32 attribute2{};
    char cusa_name[10]{};
    u8 debug_level{};
    u8 slv_flags{};
    u8 mini_app_dmem_flags{};
    u8 render_mode{};
    u8 mdbg_out{};
    u8 required_hdcp_type{};
    u64 preload_prx_flags{};
    s32 attribute1{};
    s32 has_param_sfo{};
    u32 title_workaround_type{};
    s32 title_workaround_align{};
    u64 title_workaround_ids[2]{};
};
static_assert(sizeof(KernelAppInfo) == 0x48);

enum class ProcType : s32 {
    Invalid = -1,
    BigApp = 0,
    MiniApp = 1,
    System = 2,
    NonGameMiniApp = 3,
};

struct KernelAuthInfo {
    u64 app_type{};
    u64 app_caps[4]{0x2000000000000000ULL, 0, 0, 0};
    u64 app_attrs[4]{};
    u64 unknown[8]{};
};
static_assert(sizeof(KernelAuthInfo) == 0x88);

struct NamedObjEntry {
    std::string name;
    void* obj{};
    RefcountPtr<RefcountObject> kobj;
    u16 type{};
    bool opened{false};
    bool in_use{false};
};

struct NamedObjTable {
    std::mutex mutex;
    std::vector<NamedObjEntry> entries;
};

struct KThread;

struct Proc {
    s32 p_pid{0xBAD1};
    ProcType p_ptype{ProcType::BigApp};
    s32 p_direct_pool_id{1};
    bool p_in_sandbox{true};
    std::string p_randomized_path{"0000000000"};
    DynlibsInfo p_dynlib;
    Libraries::HleModuleRegistry hle_modules;
    Core::NativeThread main_thread;
    VAddr initial_stack_start{};
    u64 initial_stack_size{};
    KernelAppInfo app_info{};
    bool app_info_initialized{};
    KernelAuthInfo cr_authinfo{};
    NamedObjTable p_id_set;
    std::mutex p_threads_mtx;
    std::vector<std::shared_ptr<KThread>> p_threads;
    std::atomic<s32> next_tid{100001};
    std::string p_comm;
    std::mutex p_sigacts_mtx;
    std::array<SigAction, MaxSignals> p_sigacts{};
};

Proc& CurProc();

KernelError SysDynlibGetList(KThread& td, s32* handles, u64 capacity, u64* count);
KernelError SysDynlibGetList2(KThread& td, s32* handles, u64 capacity, u64* count);
KernelError SysDynlibGetProcParam(KThread& td, VAddr* address, u64* size);
KernelError SysDynlibDlsym(KThread& td, s32 handle, const char* symbol, void** address);
KernelError SysDynlibLoadPrx(KThread& td, const char* path, u32 flags, s32* handle);
KernelError SysDynlibUnloadPrx(KThread& td, s32 handle);
KernelError SysDynlibLoadHle(KThread& td, const Libraries::HleModuleDefinition& definition,
                             s32* handle, u32 flags = 0);
KernelError SysDynlibGetObjMember(KThread& td, s32 handle, u32 member, VAddr* value);
KernelError SysDynlibGetInfo(KThread& td, s32 handle, OrbisKernelModuleInfo* info);
KernelError SysDynlibGetInfo2(KThread& td, s32 handle, OrbisKernelModuleInfo* info);
KernelError SysDynlibGetInfoEx(KThread& td, s32 handle, u32 flags, OrbisKernelModuleInfoEx* info);
KernelError SysDynlibProcessNeededAndRelocate(KThread& td);
KernelError SysDynlibDoCopyRelocations(KThread& td);
KernelError SysGetProcTypeInfo(KThread& td, void* info);

} // namespace Core
