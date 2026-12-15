/*
 * Copyright (c) 2026 Rizaru-Riralabs (https://github.com/rizarudesu/LSPosed-ImGui-Kit)
 * SPDX-License-Identifier: MIT
 */

#pragma once

// Pointer fungsi IL2CPP (terverifikasi dari dump.cs untuk arm64-v8a).
#if defined(__aarch64__)
struct Vec3 {
    float x;
    float y;
    float z;
};

struct RaycastHitData {
    Vec3 point;
    Vec3 normal;
    uint32_t faceID;
    float distance;
    float uvX;
    float uvY;
    int32_t collider;
};
static_assert(sizeof(RaycastHitData) == 44, "UnityEngine.RaycastHit size mismatch");

inline Pointer<float(const void *)> Time_get_timeScale;
inline Pointer<void(float, const void *)> Time_set_timeScale;

inline Pointer<void(void *, bool, const void *)> CharacterMotor_set_ColliderEnable;
inline Pointer<bool(void *, const void *)> CharacterMotor_get_IsActive;
inline Pointer<bool(void *, const void *)> CharacterMotor_get_IsFlying;
inline Pointer<Vec3(void *, const void *)> CharacterMotor_get_WorldPlacerPosition;
inline Pointer<Vec3(void *, const void *)> CharacterMotor_get_WorldBodyCenterPosition;
inline Pointer<void(void *, const void *)> CharacterMotor_MoveToNearestLane;
inline Pointer<void(void *, const void *)> CharacterCollision_ClearImpactFrame;
inline Pointer<void(void *, bool, const void *)> CharacterController_set_detectCollisions;
inline Pointer<bool(Vec3, Vec3, float, int32_t, int32_t, const void *)> Physics_RaycastMask;
inline Pointer<bool(Vec3, Vec3, RaycastHitData *, float, int32_t, int32_t, const void *)> Physics_RaycastHit;
inline Pointer<int32_t(void *, const void *)> PickupDetector_get_LayerMask;
inline Pointer<void(void *, RaycastHitData, const void *)> PickupDetector_HandleObjectHit;

inline Pointer<void *(void *, int32_t, int32_t, int32_t, const void *)> CharacterPower_ActivateOrAddPower;
inline Pointer<bool(void *, int32_t, const void *)> CharacterPower_IsPowerActive;
inline Pointer<bool(void *, const void *)> Power_IsFlightPower;

inline Pointer<void(void *, int32_t, int32_t, int32_t, int64_t, const void *)> WalletModel_AddCurrency;

inline Pointer<void(void *, int32_t, const void *)> AdsButtonWidget_NotifySuccess;
inline Pointer<void(void *, const void *)> AdsButtonWidget_ResetInteraction;
#endif

inline void Pointers() {
#if defined(__aarch64__)
    Time_get_timeScale = OFFSET("0x450CBE8");
    Time_set_timeScale = OFFSET("0x450CC10");

    CharacterMotor_set_ColliderEnable = OFFSET("0x1F3C3CC");
    CharacterMotor_get_IsActive = OFFSET("0x1F47778");
    CharacterMotor_get_IsFlying = OFFSET("0x1F4781C");
    CharacterMotor_get_WorldPlacerPosition = OFFSET("0x1F45534");
    CharacterMotor_get_WorldBodyCenterPosition = OFFSET("0x1F47890");
    CharacterMotor_MoveToNearestLane = OFFSET("0x1F4B620");
    CharacterCollision_ClearImpactFrame = OFFSET("0x1F44ED4");
    CharacterController_set_detectCollisions = OFFSET("0x455E190");
    Physics_RaycastMask = OFFSET("0x4558118");
    Physics_RaycastHit = OFFSET("0x4558604");
    PickupDetector_get_LayerMask = OFFSET("0x25C445C");
    PickupDetector_HandleObjectHit = OFFSET("0x25C4528");

    CharacterPower_ActivateOrAddPower = OFFSET("0x1F74CCC");
    CharacterPower_IsPowerActive = OFFSET("0x1F75328");
    Power_IsFlightPower = OFFSET("0x1F35898");

    WalletModel_AddCurrency = OFFSET("0x3DF985C");

    AdsButtonWidget_NotifySuccess = OFFSET("0x224F060");
    AdsButtonWidget_ResetInteraction = OFFSET("0x224EDA4");
#else
    LOGW("Subway Surfers dump.cs offsets target arm64-v8a; skipping pointer setup on non-arm64 ABI");
#endif
}
