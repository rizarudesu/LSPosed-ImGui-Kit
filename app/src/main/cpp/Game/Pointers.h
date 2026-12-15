#pragma once

// Pointer fungsi IL2CPP (terverifikasi dari dump.cs untuk arm64-v8a).
#if defined(__aarch64__)
inline Pointer<float(const void *)> Time_get_timeScale;
inline Pointer<void(float, const void *)> Time_set_timeScale;

inline Pointer<void(void *, bool, const void *)> CharacterMotor_set_ColliderEnable;
inline Pointer<void *(void *, int32_t, int32_t, int32_t, const void *)> CharacterPower_ActivateOrAddPower;
inline Pointer<bool(void *, int32_t, const void *)> CharacterPower_IsPowerActive;
inline Pointer<bool(void *, const void *)> Power_IsFlightPower;

inline Pointer<void(void *, int32_t, int32_t, int32_t, int64_t, const void *)> WalletModel_AddCurrency;

inline Pointer<void(void *, int32_t, const void *)> AdsButtonWidget_NotifySuccess;
inline Pointer<void(void *, const void *)> AdsButtonWidget_ResetInteraction;
#endif

inline void Pointers() {
#if defined(__aarch64__)
    Time_get_timeScale = OFFSET("0x450C5FC");
    Time_set_timeScale = OFFSET("0x450C624");

    CharacterMotor_set_ColliderEnable = OFFSET("0x1F3C254");
    CharacterPower_ActivateOrAddPower = OFFSET("0x1F74B30");
    CharacterPower_IsPowerActive = OFFSET("0x1F7518C");
    Power_IsFlightPower = OFFSET("0x1F35720");

    WalletModel_AddCurrency = OFFSET("0x3DF9270");

    AdsButtonWidget_NotifySuccess = OFFSET("0x224EB38");
    AdsButtonWidget_ResetInteraction = OFFSET("0x224E87C");
#else
    LOGW("Subway Surfers dump.cs offsets target arm64-v8a; skipping pointer setup on non-arm64 ABI");
#endif
}
