/*
 * Copyright (c) 2026 Rizaru-Riralabs (https://github.com/rizarudesu/LSPosed-ImGui-Kit)
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <string>
#include <utility>
#include <vector>

inline std::atomic<bool> init{false};
inline std::mutex g_imguiMutex;

using KittyMemory::ProcMap;
using KittyScanner::ElfScanner;
using KittyScanner::RegisterNativeFn;

inline ProcMap g_il2cppBaseMap;
inline ElfScanner unityMaps;

inline std::vector<MemoryPatch> memoryPatches;
inline std::vector<uint64_t> offsetVector;

inline int glHeight = 0;
inline int glWidth = 0;

inline uintptr_t string2Offset(const char *c) {
    constexpr int base = 16;
    static_assert(sizeof(uintptr_t) == sizeof(unsigned long) ||
                      sizeof(uintptr_t) == sizeof(unsigned long long),
                  "Unsupported uintptr_t size");
    if constexpr (sizeof(uintptr_t) == sizeof(unsigned long)) {
        return strtoul(c, nullptr, base);
    } else {
        return strtoull(c, nullptr, base);
    }
}

inline void DobbyHookSM(const char *libName, const char *symbol, void *replace, void **result) {
    void *ptr = DobbySymbolResolver(libName, symbol);
    if (ptr == nullptr) {
        LOGE("DobbySymbolResolver failed for %s:%s", libName, symbol);
        return;
    }
    int ret = DobbyHook(ptr, replace, result);
    if (ret != 0) {
        LOGE("DobbyHook failed for %s:%s (ret=%d)", libName, symbol, ret);
    }
}

namespace detail {
inline bool isGotRelocType(uint32_t rType) {
#if defined(__aarch64__)
    return rType == R_AARCH64_JUMP_SLOT || rType == R_AARCH64_GLOB_DAT || rType == R_AARCH64_ABS64;
#elif defined(__arm__)
    return rType == R_ARM_JUMP_SLOT || rType == R_ARM_GLOB_DAT || rType == R_ARM_ABS32;
#elif defined(__x86_64__)
    return rType == R_X86_64_JUMP_SLOT || rType == R_X86_64_GLOB_DAT || rType == R_X86_64_64;
#elif defined(__i386__)
    return rType == R_386_JMP_SLOT || rType == R_386_GLOB_DAT || rType == R_386_32;
#else
    (void)rType;
    return false;
#endif
}

template <typename RelocT>
inline size_t patchRelocTable(
    uintptr_t tableAddr,
    size_t tableSize,
    size_t entrySize,
    uintptr_t loadBias,
    uintptr_t symTab,
    size_t symEnt,
    uintptr_t strTab,
    size_t strSz,
    const char *symbolName,
    void *replace,
    void **orig
) {
    if (tableAddr == 0 || tableSize == 0 || entrySize < sizeof(RelocT)) {
        return 0;
    }
    if (tableAddr < loadBias) {
        tableAddr += loadBias;
    }
    if (!KittyMemory::getAddressMap(tableAddr).readable) {
        return 0;
    }

    size_t patched = 0;
    size_t count = tableSize / entrySize;
    for (size_t i = 0; i < count; ++i) {
        const auto *entry = reinterpret_cast<const RelocT *>(tableAddr + i * entrySize);
        if (!isGotRelocType(static_cast<uint32_t>(KT_ELFW(R_TYPE)(entry->r_info)))) {
            continue;
        }
        size_t symIdx = static_cast<size_t>(KT_ELFW(R_SYM)(entry->r_info));
        const auto *sym = reinterpret_cast<const KT_ElfW(Sym) *>(symTab + symIdx * symEnt);
        if (sym->st_name >= strSz) {
            continue;
        }
        const char *name = reinterpret_cast<const char *>(strTab + sym->st_name);
        if (std::strcmp(name, symbolName) != 0) {
            continue;
        }

        uintptr_t slotAddr = loadBias + static_cast<uintptr_t>(entry->r_offset);
        void *currentPtr = nullptr;
        if (!KittyMemory::memRead(slotAddr, &currentPtr, sizeof(void *))) {
            continue;
        }
        if (currentPtr == replace) {
            ++patched;
            continue;
        }
        if (KittyMemory::memWrite(slotAddr, &replace, sizeof(void *))) {
            if (orig != nullptr && *orig == nullptr) {
                *orig = currentPtr;
            }
            ++patched;
        }
    }
    return patched;
}
} // namespace detail

/**
 * Replaces an imported symbol's GOT/PLT entry in an already-loaded ELF without
 * modifying the target library's code pages (required under binary translators
 * such as libndk_translation where system library stubs are 8-byte placeholders).
 */
inline bool hookElfGotSymbol(const ElfScanner &elf, const char *symbolName, void *replace, void **orig) {
    if (!elf.isValid() || symbolName == nullptr || replace == nullptr) {
        return false;
    }

    uintptr_t loadBias = elf.loadBias();
    uintptr_t symTab = elf.symbolTable();
    uintptr_t strTab = elf.stringTable();
    size_t strSz = elf.stringTableSize();
    size_t symEnt = elf.symbolEntrySize();
    if (loadBias == 0 || symTab == 0 || strTab == 0 || strSz == 0 || symEnt < sizeof(KT_ElfW(Sym))) {
        return false;
    }

    uintptr_t jmpRel = 0;
    size_t pltRelSz = 0;
    KT_ElfW(Sxword) pltRelType = 0;
    uintptr_t rela = 0;
    size_t relaSz = 0;
    size_t relaEnt = sizeof(KT_ElfW(Rela));
    uintptr_t rel = 0;
    size_t relSz = 0;
    size_t relEnt = sizeof(KT_ElfW(Rel));

    for (const auto &dyn : elf.dynamics()) {
        switch (dyn.d_tag) {
            case DT_JMPREL: jmpRel = static_cast<uintptr_t>(dyn.d_un.d_ptr); break;
            case DT_PLTRELSZ: pltRelSz = static_cast<size_t>(dyn.d_un.d_val); break;
            case DT_PLTREL: pltRelType = static_cast<KT_ElfW(Sxword)>(dyn.d_un.d_val); break;
            case DT_RELA: rela = static_cast<uintptr_t>(dyn.d_un.d_ptr); break;
            case DT_RELASZ: relaSz = static_cast<size_t>(dyn.d_un.d_val); break;
            case DT_RELAENT: relaEnt = static_cast<size_t>(dyn.d_un.d_val); break;
            case DT_REL: rel = static_cast<uintptr_t>(dyn.d_un.d_ptr); break;
            case DT_RELSZ: relSz = static_cast<size_t>(dyn.d_un.d_val); break;
            case DT_RELENT: relEnt = static_cast<size_t>(dyn.d_un.d_val); break;
            default: break;
        }
    }

    size_t patched = 0;
    if (jmpRel != 0 && pltRelSz != 0) {
        if (pltRelType == DT_REL) {
            patched += detail::patchRelocTable<KT_ElfW(Rel)>(
                jmpRel, pltRelSz, sizeof(KT_ElfW(Rel)), loadBias, symTab, symEnt, strTab, strSz, symbolName, replace, orig);
        } else {
            patched += detail::patchRelocTable<KT_ElfW(Rela)>(
                jmpRel, pltRelSz, sizeof(KT_ElfW(Rela)), loadBias, symTab, symEnt, strTab, strSz, symbolName, replace, orig);
        }
    }
    patched += detail::patchRelocTable<KT_ElfW(Rela)>(
        rela, relaSz, relaEnt, loadBias, symTab, symEnt, strTab, strSz, symbolName, replace, orig);
    patched += detail::patchRelocTable<KT_ElfW(Rel)>(
        rel, relSz, relEnt, loadBias, symTab, symEnt, strTab, strSz, symbolName, replace, orig);

    return patched > 0;
}

inline bool installHook(const char *offsetHex, void *replace, void **orig, const char *symbolName) {
    if (g_il2cppBaseMap.startAddress == 0) {
        LOGE("HOOK skipped (%s): libil2cpp.so base is 0", symbolName);
        return false;
    }
    void *target = reinterpret_cast<void *>(g_il2cppBaseMap.startAddress + string2Offset(offsetHex));
    int ret = DobbyHook(target, replace, orig);
    if (ret != 0) {
        LOGE("HOOK failed (%s @ %s): DobbyHook=%d", symbolName, offsetHex, ret);
        return false;
    }
    return true;
}

inline bool installAbsHook(void *target, void *replace, void **orig, const char *symbolName) {
    if (target == nullptr) {
        LOGE("HOOKD_ABS skipped (%s): null target", symbolName);
        return false;
    }
    int ret = DobbyHook(target, replace, orig);
    if (ret != 0) {
        LOGE("HOOKD_ABS failed (%s): DobbyHook=%d", symbolName, ret);
        return false;
    }
    return true;
}

inline void patchOffset(uint64_t offset, std::string hexBytes, bool isOn) {
    MemoryPatch patch;

    auto itr = std::find(offsetVector.begin(), offsetVector.end(), offset);
    if (itr != offsetVector.end()) {
        patch = memoryPatches[static_cast<size_t>(std::distance(offsetVector.begin(), itr))];
    } else {
        patch = MemoryPatch::createWithHex(offset, std::move(hexBytes));
        memoryPatches.push_back(patch);
        offsetVector.push_back(offset);
    }

    if (!patch.isValid()) {
        return;
    }
    if (isOn && patch.get_CurrBytes() == patch.get_OrigBytes()) {
        patch.Modify();
    } else if (!isOn && patch.get_CurrBytes() != patch.get_OrigBytes()) {
        patch.Restore();
    }
}

template <typename T>
inline T &GetField(void *instance, uint64_t offset) {
    return *reinterpret_cast<T *>(reinterpret_cast<uint64_t>(instance) + offset);
}

#define HOOK(offset, ptr, orig) \
    installHook(offset, reinterpret_cast<void *>(ptr), reinterpret_cast<void **>(&orig), #ptr)
#define HOOKD(offset, func) \
    installHook(offset, reinterpret_cast<void *>(func), reinterpret_cast<void **>(&old_##func), #func)
#define HOOKD_ABS(offset, func) \
    installAbsHook(reinterpret_cast<void *>(offset), reinterpret_cast<void *>(func), \
                   reinterpret_cast<void **>(&old_##func), #func)
#define HOOKD_NORIG(offset, func) \
    installHook(offset, reinterpret_cast<void *>(func), nullptr, #func)
#define PATCH(offset, hex) \
    patchOffset(g_il2cppBaseMap.startAddress + string2Offset(offset), hex, true)
#define PATCH_SWITCH(offset, hex, boolean) \
    patchOffset(g_il2cppBaseMap.startAddress + string2Offset(offset), hex, boolean)
#define RESTORE(offset) \
    patchOffset(g_il2cppBaseMap.startAddress + string2Offset(offset), "", false)
#define OFFSET(offset) (g_il2cppBaseMap.startAddress + string2Offset(offset))
