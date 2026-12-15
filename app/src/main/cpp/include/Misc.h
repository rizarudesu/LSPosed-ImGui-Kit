#pragma once

#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <string>
#include <utility>
#include <vector>

inline bool init = false;

using KittyMemory::ProcMap;
using KittyScanner::ElfScanner;
using KittyScanner::RegisterNativeFn;

inline ProcMap g_il2cppBaseMap;
inline ElfScanner unityMaps;

inline std::vector<MemoryPatch> memoryPatches;
inline std::vector<uint64_t> offsetVector;

inline int glHeight = 0;
inline int glWidth = 0;

inline void DobbyHookSM(const char *libName, const char *symbol, void *replace, void **result) {
    void *ptr = DobbySymbolResolver(libName, symbol);
    if (ptr == nullptr) {
        LOGE("DobbySymbolResolver failed for %s:%s", libName, symbol);
        return;
    }
    DobbyHook(ptr, replace, result);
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

template <typename T>
inline T &GetField(void *instance, uint64_t offset) {
    return *reinterpret_cast<T *>(reinterpret_cast<uint64_t>(instance) + offset);
}

#define HOOK(offset, ptr, orig) \
    DobbyHook(reinterpret_cast<void *>(g_il2cppBaseMap.startAddress + string2Offset(offset)), \
              reinterpret_cast<void *>(ptr), reinterpret_cast<void **>(&orig))
#define HOOKD(offset, func) \
    DobbyHook(reinterpret_cast<void *>(g_il2cppBaseMap.startAddress + string2Offset(offset)), \
              reinterpret_cast<void *>(func), reinterpret_cast<void **>(&old_##func))
#define HOOKD_ABS(offset, func) \
    DobbyHook(reinterpret_cast<void *>(offset), reinterpret_cast<void *>(func), \
              reinterpret_cast<void **>(&old_##func))
#define HOOKD_NORIG(offset, func) \
    DobbyHook(reinterpret_cast<void *>(g_il2cppBaseMap.startAddress + string2Offset(offset)), \
              reinterpret_cast<void *>(func), nullptr)
#define PATCH(offset, hex) \
    patchOffset(g_il2cppBaseMap.startAddress + string2Offset(offset), hex, true)
#define PATCH_SWITCH(offset, hex, boolean) \
    patchOffset(g_il2cppBaseMap.startAddress + string2Offset(offset), hex, boolean)
#define RESTORE(offset) \
    patchOffset(g_il2cppBaseMap.startAddress + string2Offset(offset), "", false)
#define OFFSET(offset) (g_il2cppBaseMap.startAddress + string2Offset(offset))
