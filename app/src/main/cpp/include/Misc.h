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
