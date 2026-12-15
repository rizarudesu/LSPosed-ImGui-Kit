/*
 * Copyright (c) 2026 Rizaru-Riralabs (https://github.com/rizarudesu/LSPosed-ImGui-Kit)
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <algorithm>
#include <cstdint>

// Seluruh RVA berasal dari dump.cs (arm64-v8a).
#if defined(__aarch64__)

namespace {

inline thread_local bool g_inGhostInternalCall = false;
inline thread_local bool g_inPickupScope = false;

struct ScopedFlag {
    bool &flag;
    bool prev;
    explicit ScopedFlag(bool &target) : flag(target), prev(target) {
        flag = true;
    }
    ~ScopedFlag() {
        flag = prev;
    }
};

// ============================================================================
// 1. Unity Main Thread Tick & TimeScale
// ============================================================================
inline void (*old_UnityTimeManager_Update)(void *instance, const void *method) = nullptr;
inline void hook_UnityTimeManager_Update(void *instance, const void *method) {
    old_UnityTimeManager_Update(instance, method);

    // Proses antrean inject currency persisten secara aman di Unity Main Thread
    void *wallet = GameValues::cached_wallet_model.load();
    if (wallet != nullptr && WalletModel_AddCurrency.isValid()) {
        uint64_t packed = GameValues::pending_add_currency.exchange(0, std::memory_order_acq_rel);
        if (packed != 0) {
            int32_t type = static_cast<int32_t>(packed >> 32);
            int32_t amount = static_cast<int32_t>(packed & 0xFFFFFFFFULL);
            if (type > 0 && amount > 0) {
                WalletModel_AddCurrency(wallet, type, amount, 0, 0, nullptr);
            }
        }
    }

    // Sinkronisasi TimeScale ketika slider / toggle diubah saat game tidak pause
    if (GameValues::time_scale_dirty.exchange(false) &&
        Time_get_timeScale.isValid() &&
        Time_set_timeScale.isValid()) {
        float current = Time_get_timeScale(nullptr);
        if (current > 0.01f) {
            float target = GameValues::feature_time_scale.load() ? GameValues::time_scale.load() : 1.0f;
            Time_set_timeScale(target, nullptr);
        }
    }
}

inline void (*old_Time_set_timeScale)(float value, const void *method) = nullptr;
inline void hook_Time_set_timeScale(float value, const void *method) {
    // Biarkan pause (0.0f) tetap bekerja normal
    if (GameValues::feature_time_scale && value > 0.01f) {
        old_Time_set_timeScale(value * GameValues::time_scale, method);
        return;
    }
    old_Time_set_timeScale(value, method);
}

// ============================================================================
// 2. Player & Movement (CharacterMotor, CharacterMotorAbilities, Stumble)
// ============================================================================
inline bool IsCharacterOverlappingObstacle(void *motor) {
    if (motor == nullptr ||
        !CharacterMotor_get_WorldBodyCenterPosition.isValid() ||
        !Physics_RaycastMask.isValid()) {
        return false;
    }

    const Vec3 center = CharacterMotor_get_WorldBodyCenterPosition(motor, nullptr);
    constexpr int32_t kAllLayers = -1;
    // QueryTriggerInteraction.Ignore = 1 agar trigger koin/zona tidak dianggap tembok.
    constexpr int32_t kIgnoreTriggers = 1;
    const float probeY = center.y + 0.5f;

    struct RayProbe {
        Vec3 origin;
        Vec3 dir;
        float dist;
    };
    // Skala WorldConstants: CellWidth=20, CellHeight=14, CellDepth=11.25.
    // Probe X dibatasi ±7.5f agar tetap berada di dalam lane aktif (lebar 20).
    const RayProbe probes[] = {
        {Vec3{center.x, probeY, center.z + 8.0f}, Vec3{0.0f, 0.0f, -1.0f}, 16.0f},
        {Vec3{center.x, probeY, center.z - 8.0f}, Vec3{0.0f, 0.0f, 1.0f}, 16.0f},
        {Vec3{center.x - 7.5f, probeY, center.z}, Vec3{1.0f, 0.0f, 0.0f}, 15.0f},
        {Vec3{center.x + 7.5f, probeY, center.z}, Vec3{-1.0f, 0.0f, 0.0f}, 15.0f},
        {Vec3{center.x, center.y + 12.0f, center.z}, Vec3{0.0f, -1.0f, 0.0f}, 11.0f},
    };
    for (const auto &probe : probes) {
        if (Physics_RaycastMask(probe.origin, probe.dir, probe.dist, kAllLayers, kIgnoreTriggers, nullptr)) {
            return true;
        }
    }
    return false;
}

inline void SetGhostColliderBypass(void *motor, bool bypass) {
    if (motor == nullptr) {
        return;
    }

    ScopedFlag guard(g_inGhostInternalCall);

    if (!bypass && CharacterMotor_get_WorldPlacerPosition.isValid() && CharacterMotor_MoveToNearestLane.isValid()) {
        Vec3 pos = CharacterMotor_get_WorldPlacerPosition(motor, nullptr);
        if (pos.x < -25.0f || pos.x > 25.0f) {
            CharacterMotor_MoveToNearestLane(motor, nullptr);
        }
    }

    void *collision = GetField<void *>(motor, 0xB8);
    if (collision != nullptr && CharacterCollision_ClearImpactFrame.isValid()) {
        CharacterCollision_ClearImpactFrame(collision, nullptr);
    }

    const bool targetEnable = bypass ? false : GameValues::game_collider_enable.load();
    void *controller = GetField<void *>(motor, 0xC0);
    if (controller != nullptr && CharacterController_set_detectCollisions.isValid()) {
        CharacterController_set_detectCollisions(controller, targetEnable, nullptr);
    }

    const bool isFlying = CharacterMotor_get_IsFlying.isValid() && CharacterMotor_get_IsFlying(motor, nullptr);
    if ((bypass || !isFlying) && CharacterMotor_set_ColliderEnable.isValid()) {
        CharacterMotor_set_ColliderEnable(motor, targetEnable, nullptr);
    }
}

inline void (*old_CharacterMotor_StartMotor)(void *instance, float elapsedRunTime, const void *method) = nullptr;
inline void hook_CharacterMotor_StartMotor(void *instance, float elapsedRunTime, const void *method) {
    GameValues::game_collider_enable.store(true);
    GameValues::god_unstick_frames.store(0);
    GameValues::ghost_restore_wait_frames.store(0);
    if (!GameValues::feature_ghost_mode) {
        GameValues::ghost_restore_pending.store(false);
    }
    old_CharacterMotor_StartMotor(instance, elapsedRunTime, method);
}

inline void (*old_CharacterMotor_ResetMotor)(void *instance, bool soft, const void *method) = nullptr;
inline void hook_CharacterMotor_ResetMotor(void *instance, bool soft, const void *method) {
    GameValues::game_collider_enable.store(true);
    GameValues::god_unstick_frames.store(0);
    GameValues::ghost_restore_wait_frames.store(0);
    GameValues::cached_character_motor.store(nullptr);
    GameValues::cached_pickup_detector.store(nullptr);
    GameValues::motor_ready.store(false);
    if (!GameValues::feature_ghost_mode) {
        GameValues::ghost_restore_pending.store(false);
    }
    old_CharacterMotor_ResetMotor(instance, soft, method);
}

inline void (*old_CharacterMotor_UpdateMovement)(void *instance, const void *method) = nullptr;
inline void hook_CharacterMotor_UpdateMovement(void *instance, const void *method) {
    if (instance != nullptr) {
        GameValues::cached_character_motor.store(instance);
        GameValues::motor_ready.store(true);
        GameValues::in_active_run.store(true);

        if (GameValues::feature_ghost_mode) {
            GameValues::ghost_mode_dirty.store(false);
            GameValues::ghost_restore_pending.store(false);
            GameValues::ghost_restore_wait_frames.store(0);
            GameValues::god_unstick_frames.store(0);
            SetGhostColliderBypass(instance, true);
        } else if (GameValues::god_unstick_frames.load() > 0) {
            int remainingUnstick = GameValues::god_unstick_frames.fetch_sub(1) - 1;
            int waitFrames = GameValues::ghost_restore_wait_frames.fetch_add(1) + 1;
            const bool keepBypass =
                (remainingUnstick > 0 || IsCharacterOverlappingObstacle(instance)) &&
                waitFrames < 90;
            if (keepBypass) {
                SetGhostColliderBypass(instance, true);
            } else {
                GameValues::god_unstick_frames.store(0);
                GameValues::ghost_restore_wait_frames.store(0);
                SetGhostColliderBypass(instance, false);
            }
        } else if (GameValues::ghost_restore_pending.load() || GameValues::ghost_mode_dirty.exchange(false)) {
            GameValues::ghost_restore_pending.store(true);
            int waitFrames = GameValues::ghost_restore_wait_frames.fetch_add(1) + 1;
            if (IsCharacterOverlappingObstacle(instance) && waitFrames < 120) {
                SetGhostColliderBypass(instance, true);
            } else {
                GameValues::ghost_restore_pending.store(false);
                GameValues::ghost_restore_wait_frames.store(0);
                SetGhostColliderBypass(instance, false);
            }
        }
    }
    old_CharacterMotor_UpdateMovement(instance, method);
}

inline bool (*old_CharacterMotor_CanChangeLane)(void *instance, int32_t direction, const void *method) = nullptr;
inline bool hook_CharacterMotor_CanChangeLane(void *instance, int32_t direction, const void *method) {
    if (GameValues::feature_ghost_mode && instance != nullptr) {
        // CharacterMotor._laneStateInfo (0x108) + LaneStateInfo.TargetLane (0x14) = 0x11C
        int32_t targetLane = GetField<int32_t>(instance, 0x11C);
        int32_t nextLane = targetLane + direction;
        return nextLane >= 0 && nextLane <= 2;
    }
    return old_CharacterMotor_CanChangeLane(instance, direction, method);
}

inline bool (*old_CharacterMotor_IsChangingLaneTowardsBoundary)(void *instance, int32_t direction, const void *method) = nullptr;
inline bool hook_CharacterMotor_IsChangingLaneTowardsBoundary(void *instance, int32_t direction, const void *method) {
    if (GameValues::feature_ghost_mode) {
        return false;
    }
    return old_CharacterMotor_IsChangingLaneTowardsBoundary(instance, direction, method);
}

inline bool (*old_CharacterMotor_get_CanJump)(void *instance, const void *method) = nullptr;
inline bool hook_CharacterMotor_get_CanJump(void *instance, const void *method) {
    if (GameValues::feature_infinite_jump) {
        return true;
    }
    return old_CharacterMotor_get_CanJump(instance, method);
}

inline bool (*old_CharacterMotor_get_HasMultiJumpsRemaining)(void *instance, const void *method) = nullptr;
inline bool hook_CharacterMotor_get_HasMultiJumpsRemaining(void *instance, const void *method) {
    if (GameValues::feature_infinite_jump) {
        return true;
    }
    return old_CharacterMotor_get_HasMultiJumpsRemaining(instance, method);
}

inline int32_t (*old_Abilities_get_JumpLimit)(void *instance, const void *method) = nullptr;
inline int32_t hook_Abilities_get_JumpLimit(void *instance, const void *method) {
    if (GameValues::feature_infinite_jump) {
        return 9999;
    }
    return old_Abilities_get_JumpLimit(instance, method);
}

inline float (*old_Abilities_get_JumpHeight)(void *instance, const void *method) = nullptr;
inline float hook_Abilities_get_JumpHeight(void *instance, const void *method) {
    float base = old_Abilities_get_JumpHeight(instance, method);
    if (GameValues::feature_high_jump) {
        return base * GameValues::jump_multiplier;
    }
    return base;
}

inline float (*old_Abilities_get_AirJumpHeight)(void *instance, const void *method) = nullptr;
inline float hook_Abilities_get_AirJumpHeight(void *instance, const void *method) {
    float base = old_Abilities_get_AirJumpHeight(instance, method);
    if (GameValues::feature_high_jump) {
        return base * GameValues::jump_multiplier;
    }
    return base;
}

inline float (*old_Abilities_get_Gravity)(void *instance, const void *method) = nullptr;
inline float hook_Abilities_get_Gravity(void *instance, const void *method) {
    float base = old_Abilities_get_Gravity(instance, method);
    if (GameValues::feature_low_gravity) {
        return base * GameValues::gravity_multiplier;
    }
    return base;
}

inline float (*old_Abilities_get_SpeedMultiplier)(void *instance, const void *method) = nullptr;
inline float hook_Abilities_get_SpeedMultiplier(void *instance, const void *method) {
    float base = old_Abilities_get_SpeedMultiplier(instance, method);
    if (GameValues::feature_speed_hack) {
        return base * GameValues::speed_multiplier;
    }
    return base;
}

inline float (*old_CharacterMotor_get_SpeedModifier)(void *instance, const void *method) = nullptr;
inline float hook_CharacterMotor_get_SpeedModifier(void *instance, const void *method) {
    float base = old_CharacterMotor_get_SpeedModifier(instance, method);
    if (GameValues::feature_speed_hack) {
        return base * GameValues::speed_multiplier;
    }
    return base;
}

inline float (*old_Abilities_get_LaneChangeDuration)(void *instance, const void *method) = nullptr;
inline float hook_Abilities_get_LaneChangeDuration(void *instance, const void *method) {
    float base = old_Abilities_get_LaneChangeDuration(instance, method);
    if (GameValues::feature_fast_lane) {
        return base * 0.25f;
    }
    return base;
}

inline bool (*old_Abilities_get_NoLowerCollision)(void *instance, const void *method) = nullptr;
inline bool hook_Abilities_get_NoLowerCollision(void *instance, const void *method) {
    if (GameValues::feature_god_mode) {
        return true;
    }
    return old_Abilities_get_NoLowerCollision(instance, method);
}

inline bool (*old_Abilities_get_NoCornerCollision)(void *instance, const void *method) = nullptr;
inline bool hook_Abilities_get_NoCornerCollision(void *instance, const void *method) {
    if (GameValues::feature_god_mode) {
        return true;
    }
    return old_Abilities_get_NoCornerCollision(instance, method);
}

inline void (*old_StumbleBehaviour_Kill)(void *instance, void *deathCause, const void *method) = nullptr;
inline void hook_StumbleBehaviour_Kill(void *instance, void *deathCause, const void *method) {
    if (GameValues::feature_god_mode || GameValues::feature_ghost_mode) {
        return;
    }
    old_StumbleBehaviour_Kill(instance, deathCause, method);
}

inline void (*old_StumbleBehaviour_Stumble)(void *instance, void *deathCause, const void *method) = nullptr;
inline void hook_StumbleBehaviour_Stumble(void *instance, void *deathCause, const void *method) {
    if (GameValues::feature_god_mode || GameValues::feature_ghost_mode) {
        return;
    }
    old_StumbleBehaviour_Stumble(instance, deathCause, method);
}

inline void (*old_CharacterStumble_KillType)(void *instance, int32_t stumbleType, const void *method) = nullptr;
inline void hook_CharacterStumble_KillType(void *instance, int32_t stumbleType, const void *method) {
    if (GameValues::feature_god_mode || GameValues::feature_ghost_mode) {
        return;
    }
    old_CharacterStumble_KillType(instance, stumbleType, method);
}

inline void (*old_CharacterStumble_StumbleEntity)(void *instance, int32_t group, int32_t entityType, const void *method) = nullptr;
inline void hook_CharacterStumble_StumbleEntity(void *instance, int32_t group, int32_t entityType, const void *method) {
    if (GameValues::feature_god_mode || GameValues::feature_ghost_mode) {
        return;
    }
    old_CharacterStumble_StumbleEntity(instance, group, entityType, method);
}

inline void (*old_CharacterStumble_StumbleType)(void *instance, int32_t group, int32_t stumbleType, const void *method) = nullptr;
inline void hook_CharacterStumble_StumbleType(void *instance, int32_t group, int32_t stumbleType, const void *method) {
    if (GameValues::feature_god_mode || GameValues::feature_ghost_mode) {
        return;
    }
    old_CharacterStumble_StumbleType(instance, group, stumbleType, method);
}

inline bool (*old_CharacterCollision_get_ColliderEnable)(void *instance, const void *method) = nullptr;
inline bool hook_CharacterCollision_get_ColliderEnable(void *instance, const void *method) {
    if (g_inGhostInternalCall) {
        return old_CharacterCollision_get_ColliderEnable(instance, method);
    }
    if (g_inPickupScope) {
        return true;
    }
    if (GameValues::feature_ghost_mode || GameValues::ghost_restore_pending.load() || GameValues::god_unstick_frames.load() > 0) {
        return false;
    }
    return old_CharacterCollision_get_ColliderEnable(instance, method);
}

inline void (*old_CharacterCollision_set_ColliderEnable)(void *instance, bool value, const void *method) = nullptr;
inline void hook_CharacterCollision_set_ColliderEnable(void *instance, bool value, const void *method) {
    if (!g_inGhostInternalCall) {
        GameValues::game_collider_enable.store(value);
    }
    old_CharacterCollision_set_ColliderEnable(instance, value, method);
    if (!g_inGhostInternalCall && instance != nullptr &&
        (GameValues::feature_ghost_mode || GameValues::ghost_restore_pending.load() || GameValues::god_unstick_frames.load() > 0)) {
        ScopedFlag guard(g_inGhostInternalCall);
        if (value) {
            old_CharacterCollision_set_ColliderEnable(instance, false, method);
        }
        void *controller = GetField<void *>(instance, 0x30);
        if (controller != nullptr && CharacterController_set_detectCollisions.isValid()) {
            CharacterController_set_detectCollisions(controller, false, nullptr);
        }
    }
}

inline void (*old_CharacterCollision_OnControllerColliderHit)(void *instance, void *hit, const void *method) = nullptr;
inline void hook_CharacterCollision_OnControllerColliderHit(void *instance, void *hit, const void *method) {
    if (GameValues::feature_ghost_mode || GameValues::ghost_restore_pending.load()) {
        return;
    }
    if (GameValues::feature_god_mode && instance != nullptr && hit != nullptr) {
        // ControllerColliderHit.m_Normal (0x2C) -> .z (0x34)
        float normalZ = GetField<float>(hit, 0x34);
        if (normalZ < -0.8f) {
            GameValues::god_unstick_frames.store(15);
            GameValues::ghost_restore_wait_frames.store(0);
            if (CharacterCollision_ClearImpactFrame.isValid()) {
                CharacterCollision_ClearImpactFrame(instance, nullptr);
            }
            void *controller = GetField<void *>(instance, 0x30);
            if (controller != nullptr && CharacterController_set_detectCollisions.isValid()) {
                CharacterController_set_detectCollisions(controller, false, nullptr);
            }
            return;
        }
    }
    old_CharacterCollision_OnControllerColliderHit(instance, hit, method);
}

inline void CollectPickupsNearCharacter(void *pickupDetector) {
    if (pickupDetector == nullptr ||
        !GameValues::in_active_run.load() ||
        !Physics_RaycastHit.isValid() ||
        !PickupDetector_HandleObjectHit.isValid() ||
        !CharacterMotor_get_WorldBodyCenterPosition.isValid() ||
        !CharacterMotor_get_IsActive.isValid()) {
        return;
    }

    if (Time_get_timeScale.isValid() && Time_get_timeScale(nullptr) <= 0.01f) {
        return;
    }

    void *motor = GetField<void *>(pickupDetector, 0x20);
    if (motor == nullptr || !CharacterMotor_get_IsActive(motor, nullptr)) {
        return;
    }

    int32_t layerMask = PickupDetector_get_LayerMask.isValid()
        ? PickupDetector_get_LayerMask(pickupDetector, nullptr)
        : GetField<int32_t>(pickupDetector, 0x60);
    if (layerMask == 0) {
        layerMask = GetField<int32_t>(pickupDetector, 0x60);
        if (layerMask == 0) {
            return;
        }
    }

    const Vec3 center = CharacterMotor_get_WorldBodyCenterPosition(motor, nullptr);
    constexpr int32_t kCollideTriggers = 2;
    struct PickupProbe {
        Vec3 origin;
        Vec3 dir;
        float dist;
    };
    // Sapuan rapat seukuran hitbox karakter di lane aktif saja (tanpa efek magnet antar-lane).
    const PickupProbe probes[] = {
        {Vec3{center.x, center.y, center.z - 5.0f}, Vec3{0.0f, 0.0f, 1.0f}, 12.0f},
        {Vec3{center.x, center.y - 2.0f, center.z - 5.0f}, Vec3{0.0f, 0.0f, 1.0f}, 12.0f},
        {Vec3{center.x, center.y + 2.5f, center.z - 5.0f}, Vec3{0.0f, 0.0f, 1.0f}, 12.0f},
        {Vec3{center.x, center.y + 5.0f, center.z}, Vec3{0.0f, -1.0f, 0.0f}, 7.5f},
        {Vec3{center.x - 4.0f, center.y, center.z}, Vec3{1.0f, 0.0f, 0.0f}, 8.0f},
    };
    for (const auto &probe : probes) {
        RaycastHitData hit{};
        if (Physics_RaycastHit(probe.origin, probe.dir, &hit, probe.dist, layerMask, kCollideTriggers, nullptr)) {
            PickupDetector_HandleObjectHit(pickupDetector, hit, nullptr);
        }
    }
}

inline bool (*old_PickupDetector_ShouldSkipCheckCollisions)(void *instance, const void *method) = nullptr;
inline bool hook_PickupDetector_ShouldSkipCheckCollisions(void *instance, const void *method) {
    if (instance != nullptr) {
        GameValues::cached_pickup_detector.store(instance);
    }
    if (GameValues::feature_ghost_mode && GameValues::in_active_run.load() && instance != nullptr) {
        if (Time_get_timeScale.isValid() && Time_get_timeScale(nullptr) <= 0.01f) {
            return true;
        }
        void *motor = GetField<void *>(instance, 0x20);
        if (motor != nullptr && CharacterMotor_get_IsActive.isValid() && CharacterMotor_get_IsActive(motor, nullptr)) {
            return false;
        }
    }
    return old_PickupDetector_ShouldSkipCheckCollisions(instance, method);
}

inline void (*old_ObjectDetector_Update)(void *instance, const void *method) = nullptr;
inline void hook_ObjectDetector_Update(void *instance, const void *method) {
    if (instance != nullptr &&
        GameValues::feature_ghost_mode &&
        instance == GameValues::cached_pickup_detector.load()) {
        ScopedFlag pickupGuard(g_inPickupScope);
        old_ObjectDetector_Update(instance, method);
        CollectPickupsNearCharacter(instance);
        return;
    }
    old_ObjectDetector_Update(instance, method);
}

// ============================================================================
// 3. Powerups (CharacterPower, Power, PowerConfig)
// ============================================================================
inline void (*old_CharacterPower_UpdatePowers)(void *instance, const void *method) = nullptr;
inline void hook_CharacterPower_UpdatePowers(void *instance, const void *method) {
    if (instance != nullptr) {
        GameValues::cached_character_power.store(instance);
        GameValues::power_ready.store(true);

        if (CharacterPower_ActivateOrAddPower.isValid()) {
            int spawnType = GameValues::pending_power_spawn.exchange(0);
            if (spawnType != 0) {
                CharacterPower_ActivateOrAddPower(instance, spawnType, 5, 0, nullptr);
            }

            if (GameValues::feature_auto_magnet &&
                CharacterPower_IsPowerActive.isValid() &&
                !CharacterPower_IsPowerActive(instance, 102, nullptr)) {
                CharacterPower_ActivateOrAddPower(instance, 102, 5, 0, nullptr);
            }
        }
    }
    old_CharacterPower_UpdatePowers(instance, method);
}

inline void (*old_Power_UpdatePower)(void *instance, const void *method) = nullptr;
inline void hook_Power_UpdatePower(void *instance, const void *method) {
    if (instance != nullptr && GameValues::feature_infinite_powerups) {
        // Power.Status (0x80) == 1 (StatusType.Active)
        int32_t status = GetField<int32_t>(instance, 0x80);
        if (status == 1) {
            bool isFlight = Power_IsFlightPower.isValid() && Power_IsFlightPower(instance, nullptr);
            if (!isFlight || GameValues::infinite_powerups_include_flight) {
                // Power._elapsedTime (0x38)
                GetField<float>(instance, 0x38) = 0.0f;
            }
        }
    }
    old_Power_UpdatePower(instance, method);
}

inline float (*old_PowerConfig_GetDuration)(void *instance, int32_t level, const void *method) = nullptr;
inline float hook_PowerConfig_GetDuration(void *instance, int32_t level, const void *method) {
    float base = old_PowerConfig_GetDuration(instance, level, method);
    if (GameValues::feature_powerup_duration_mult) {
        return base * GameValues::powerup_duration_mult;
    }
    return base;
}

// ============================================================================
// 4. Economy & Score (WalletModel, RunSessionData, CoreRunnerManager, Multiplier)
// ============================================================================
inline bool isUnlimitedWalletCurrency(int32_t currencyType) {
    // Coins(1), Keys(2), Hoverboards(3), HeadStarts(4), ScoreBoosters(5), EventCoins(6)
    return currencyType >= 1 && currencyType <= 6;
}

inline int32_t (*old_WalletModel_GetCurrency)(void *instance, int32_t type, const void *method) = nullptr;
inline int32_t hook_WalletModel_GetCurrency(void *instance, int32_t type, const void *method) {
    if (instance != nullptr) {
        GameValues::cached_wallet_model.store(instance);
        GameValues::wallet_ready.store(true);
    }
    int32_t orig = old_WalletModel_GetCurrency(instance, type, method);
    if (GameValues::feature_unlimited_currency && isUnlimitedWalletCurrency(type)) {
        return std::max<int32_t>(orig, 99999999);
    }
    return orig;
}

inline bool (*old_WalletModel_CanAffordObj)(void *instance, void *currencyObj, const void *method) = nullptr;
inline bool hook_WalletModel_CanAffordObj(void *instance, void *currencyObj, const void *method) {
    if (GameValues::feature_unlimited_currency) {
        return true;
    }
    return old_WalletModel_CanAffordObj(instance, currencyObj, method);
}

inline bool (*old_WalletModel_CanAffordType)(void *instance, int32_t type, int32_t amount, const void *method) = nullptr;
inline bool hook_WalletModel_CanAffordType(void *instance, int32_t type, int32_t amount, const void *method) {
    if (GameValues::feature_unlimited_currency) {
        return true;
    }
    return old_WalletModel_CanAffordType(instance, type, amount, method);
}

inline void (*old_WalletModel_RemoveTypeOrigin)(void *instance, int32_t type, int32_t origin, const void *method) = nullptr;
inline void hook_WalletModel_RemoveTypeOrigin(void *instance, int32_t type, int32_t origin, const void *method) {
    if (GameValues::feature_unlimited_currency) {
        return;
    }
    old_WalletModel_RemoveTypeOrigin(instance, type, origin, method);
}

inline void (*old_WalletModel_RemoveCurrency)(void *instance, void *currencyObj, const void *method) = nullptr;
inline void hook_WalletModel_RemoveCurrency(void *instance, void *currencyObj, const void *method) {
    if (GameValues::feature_unlimited_currency) {
        return;
    }
    old_WalletModel_RemoveCurrency(instance, currencyObj, method);
}

inline void (*old_WalletModel_RemoveCurrencyOrigin)(void *instance, void *currencyObj, int32_t origin, const void *method) = nullptr;
inline void hook_WalletModel_RemoveCurrencyOrigin(void *instance, void *currencyObj, int32_t origin, const void *method) {
    if (GameValues::feature_unlimited_currency) {
        return;
    }
    old_WalletModel_RemoveCurrencyOrigin(instance, currencyObj, origin, method);
}

inline void (*old_WalletModel_RemoveAmountOrigin)(void *instance, int32_t type, int32_t amount, int32_t origin, const void *method) = nullptr;
inline void hook_WalletModel_RemoveAmountOrigin(void *instance, int32_t type, int32_t amount, int32_t origin, const void *method) {
    if (GameValues::feature_unlimited_currency) {
        return;
    }
    old_WalletModel_RemoveAmountOrigin(instance, type, amount, origin, method);
}

inline void (*old_WalletModel_RemoveAmount)(void *instance, int32_t type, int32_t amount, const void *method) = nullptr;
inline void hook_WalletModel_RemoveAmount(void *instance, int32_t type, int32_t amount, const void *method) {
    if (GameValues::feature_unlimited_currency) {
        return;
    }
    old_WalletModel_RemoveAmount(instance, type, amount, method);
}

inline int32_t (*old_CoreRunnerManager_GetAvailableKeysForUse)(void *instance, const void *method) = nullptr;
inline int32_t hook_CoreRunnerManager_GetAvailableKeysForUse(void *instance, const void *method) {
    if (GameValues::feature_free_revive || GameValues::feature_unlimited_currency) {
        return 999;
    }
    return old_CoreRunnerManager_GetAvailableKeysForUse(instance, method);
}

inline void (*old_CoreRunnerManager_ConsumeKeys)(void *instance, int32_t keys, const void *method) = nullptr;
inline void hook_CoreRunnerManager_ConsumeKeys(void *instance, int32_t keys, const void *method) {
    if (GameValues::feature_free_revive || GameValues::feature_unlimited_currency) {
        return;
    }
    old_CoreRunnerManager_ConsumeKeys(instance, keys, method);
}

inline int32_t (*old_RunSessionData_ConsumeKeysAndGetRemaining)(void *instance, int32_t keys, const void *method) = nullptr;
inline int32_t hook_RunSessionData_ConsumeKeysAndGetRemaining(void *instance, int32_t keys, const void *method) {
    if (GameValues::feature_free_revive || GameValues::feature_unlimited_currency) {
        return 999;
    }
    return old_RunSessionData_ConsumeKeysAndGetRemaining(instance, keys, method);
}

inline void (*old_RunSessionData_AddCoins)(void *instance, int32_t coins, const void *method) = nullptr;
inline void hook_RunSessionData_AddCoins(void *instance, int32_t coins, const void *method) {
    if (GameValues::feature_coin_multiplier && coins > 0) {
        int64_t scaled = static_cast<int64_t>(coins) * static_cast<int64_t>(GameValues::coin_multiplier.load());
        coins = static_cast<int32_t>(std::min<int64_t>(scaled, INT32_MAX));
    }
    old_RunSessionData_AddCoins(instance, coins, method);
}

inline int32_t (*old_ScoreMultiplierManager_get_BaseMultiplierSum)(void *instance, const void *method) = nullptr;
inline int32_t hook_ScoreMultiplierManager_get_BaseMultiplierSum(void *instance, const void *method) {
    int32_t orig = old_ScoreMultiplierManager_get_BaseMultiplierSum(instance, method);
    if (GameValues::feature_score_multiplier) {
        return std::max<int32_t>(orig, GameValues::score_multiplier.load());
    }
    return orig;
}

inline int32_t (*old_CoreRunMultiplier_get_TotalValue)(void *instance, const void *method) = nullptr;
inline int32_t hook_CoreRunMultiplier_get_TotalValue(void *instance, const void *method) {
    int32_t orig = old_CoreRunMultiplier_get_TotalValue(instance, method);
    if (GameValues::feature_score_multiplier) {
        return std::max<int32_t>(orig, GameValues::score_multiplier.load());
    }
    return orig;
}

inline void (*old_CoreRunnerManager_StartRun)(void *instance, const void *method) = nullptr;
inline void hook_CoreRunnerManager_StartRun(void *instance, const void *method) {
    GameValues::in_active_run.store(true);
    old_CoreRunnerManager_StartRun(instance, method);
}

inline void (*old_CoreRunnerManager_FinishGame)(void *instance, const void *method) = nullptr;
inline void hook_CoreRunnerManager_FinishGame(void *instance, const void *method) {
    GameValues::in_active_run.store(false);
    GameValues::motor_ready.store(false);
    GameValues::power_ready.store(false);
    GameValues::cached_character_motor.store(nullptr);
    GameValues::cached_character_power.store(nullptr);
    GameValues::cached_pickup_detector.store(nullptr);
    GameValues::pending_power_spawn.store(0);
    old_CoreRunnerManager_FinishGame(instance, method);
}

// ============================================================================
// 5. Unlocks & Ads
// ============================================================================
inline bool (*old_AvailableCharacter_IsSkinOwned)(void *instance, void *outfitId, const void *method) = nullptr;
inline bool hook_AvailableCharacter_IsSkinOwned(void *instance, void *outfitId, const void *method) {
    if (GameValues::feature_unlock_all_characters) return true;
    return old_AvailableCharacter_IsSkinOwned(instance, outfitId, method);
}

inline bool (*old_AvailableCharacter_IsOutfitLocked)(void *instance, void *outfitId, const void *method) = nullptr;
inline bool hook_AvailableCharacter_IsOutfitLocked(void *instance, void *outfitId, const void *method) {
    if (GameValues::feature_unlock_all_characters) return false;
    return old_AvailableCharacter_IsOutfitLocked(instance, outfitId, method);
}

inline bool (*old_AvailableCharacter_IsLocked)(void *instance, void *outfitId, const void *method) = nullptr;
inline bool hook_AvailableCharacter_IsLocked(void *instance, void *outfitId, const void *method) {
    if (GameValues::feature_unlock_all_characters) return false;
    return old_AvailableCharacter_IsLocked(instance, outfitId, method);
}

inline bool (*old_AvailableCharacter_IsOutfitAvailable)(void *instance, void *skinId, const void *method) = nullptr;
inline bool hook_AvailableCharacter_IsOutfitAvailable(void *instance, void *skinId, const void *method) {
    if (GameValues::feature_unlock_all_characters) return true;
    return old_AvailableCharacter_IsOutfitAvailable(instance, skinId, method);
}

inline bool (*old_CharactersManager_IsLocked)(void *instance, void *charOutfitId, const void *method) = nullptr;
inline bool hook_CharactersManager_IsLocked(void *instance, void *charOutfitId, const void *method) {
    if (GameValues::feature_unlock_all_characters) return false;
    return old_CharactersManager_IsLocked(instance, charOutfitId, method);
}

inline bool (*old_CharactersInventoryModel_HasOutfit)(void *instance, void *charOutfitId, const void *method) = nullptr;
inline bool hook_CharactersInventoryModel_HasOutfit(void *instance, void *charOutfitId, const void *method) {
    if (GameValues::feature_unlock_all_characters) return true;
    return old_CharactersInventoryModel_HasOutfit(instance, charOutfitId, method);
}

inline bool (*old_ItemSourceManager_IsOwnedCharacter)(void *instance, void *charOutfitId, const void *method) = nullptr;
inline bool hook_ItemSourceManager_IsOwnedCharacter(void *instance, void *charOutfitId, const void *method) {
    if (GameValues::feature_unlock_all_characters) return true;
    return old_ItemSourceManager_IsOwnedCharacter(instance, charOutfitId, method);
}

inline bool (*old_AvailableBoard_get_IsOwned)(void *instance, const void *method) = nullptr;
inline bool hook_AvailableBoard_get_IsOwned(void *instance, const void *method) {
    if (GameValues::feature_unlock_all_boards) return true;
    return old_AvailableBoard_get_IsOwned(instance, method);
}

inline bool (*old_AvailableBoard_IsSkinOwned)(void *instance, void *skinId, const void *method) = nullptr;
inline bool hook_AvailableBoard_IsSkinOwned(void *instance, void *skinId, const void *method) {
    if (GameValues::feature_unlock_all_boards) return true;
    return old_AvailableBoard_IsSkinOwned(instance, skinId, method);
}

inline bool (*old_AvailableBoard_IsUpgradeOwned)(void *instance, void *upgradeId, const void *method) = nullptr;
inline bool hook_AvailableBoard_IsUpgradeOwned(void *instance, void *upgradeId, const void *method) {
    if (GameValues::feature_unlock_all_boards) return true;
    return old_AvailableBoard_IsUpgradeOwned(instance, upgradeId, method);
}

inline bool (*old_BoardsInventoryModel_IsOwned)(void *instance, void *boardId, const void *method) = nullptr;
inline bool hook_BoardsInventoryModel_IsOwned(void *instance, void *boardId, const void *method) {
    if (GameValues::feature_unlock_all_boards) return true;
    return old_BoardsInventoryModel_IsOwned(instance, boardId, method);
}

inline bool (*old_BoardsInventoryModel_HasBoardUpgrade)(void *instance, void *boardUpgradeId, const void *method) = nullptr;
inline bool hook_BoardsInventoryModel_HasBoardUpgrade(void *instance, void *boardUpgradeId, const void *method) {
    if (GameValues::feature_unlock_all_boards) return true;
    return old_BoardsInventoryModel_HasBoardUpgrade(instance, boardUpgradeId, method);
}

inline bool (*old_ItemSourceManager_IsOwnedBoard)(void *instance, void *boardUpgradeId, const void *method) = nullptr;
inline bool hook_ItemSourceManager_IsOwnedBoard(void *instance, void *boardUpgradeId, const void *method) {
    if (GameValues::feature_unlock_all_boards) return true;
    return old_ItemSourceManager_IsOwnedBoard(instance, boardUpgradeId, method);
}

inline bool (*old_AdPlacementsManager_ShouldShowInterstitial)(void *instance, void *placementId, const void *method) = nullptr;
inline bool hook_AdPlacementsManager_ShouldShowInterstitial(void *instance, void *placementId, const void *method) {
    if (GameValues::feature_no_ads) {
        return false;
    }
    return old_AdPlacementsManager_ShouldShowInterstitial(instance, placementId, method);
}

inline void (*old_AdPlacementsBannersController_Show)(void *instance, void *placementId, void *screenName, const void *method) = nullptr;
inline void hook_AdPlacementsBannersController_Show(void *instance, void *placementId, void *screenName, const void *method) {
    if (GameValues::feature_no_ads) {
        return;
    }
    old_AdPlacementsBannersController_Show(instance, placementId, screenName, method);
}

inline void (*old_AdsButtonWidget_PlayAd)(void *instance, const void *method) = nullptr;
inline void hook_AdsButtonWidget_PlayAd(void *instance, const void *method) {
    if (GameValues::feature_free_rewarded_ads &&
        instance != nullptr &&
        AdsButtonWidget_NotifySuccess.isValid() &&
        AdsButtonWidget_ResetInteraction.isValid()) {
        // AdWatchMethod::Watched = 0
        AdsButtonWidget_NotifySuccess(instance, 0, nullptr);
        AdsButtonWidget_ResetInteraction(instance, nullptr);
        return;
    }
    old_AdsButtonWidget_PlayAd(instance, method);
}

inline void (*old_AdsButtonWidget_SetState)(void *instance, int32_t state, const void *method) = nullptr;
inline void hook_AdsButtonWidget_SetState(void *instance, int32_t state, const void *method) {
    // AdVisualState: Active=0, Inactive=1, Failure=2, Hidden=3, SkipAdTickets=4, NotDefined=5, Capped=6
    if (GameValues::feature_free_rewarded_ads && (state == 1 || state == 2 || state == 6)) {
        state = 0;
    }
    old_AdsButtonWidget_SetState(instance, state, method);
}

} // namespace
#endif

inline void Hooks() {
#if defined(__aarch64__)
    // Unity Main Thread & Time
    HOOK("0x240E34C", hook_UnityTimeManager_Update, old_UnityTimeManager_Update);
    HOOK("0x450CC10", hook_Time_set_timeScale, old_Time_set_timeScale);

    // Player & Physics
    HOOK("0x1F47A74", hook_CharacterMotor_StartMotor, old_CharacterMotor_StartMotor);
    HOOK("0x1F47DB8", hook_CharacterMotor_ResetMotor, old_CharacterMotor_ResetMotor);
    HOOK("0x1F4A008", hook_CharacterMotor_UpdateMovement, old_CharacterMotor_UpdateMovement);
    HOOK("0x1F491D8", hook_CharacterMotor_CanChangeLane, old_CharacterMotor_CanChangeLane);
    HOOK("0x1F49234", hook_CharacterMotor_IsChangingLaneTowardsBoundary, old_CharacterMotor_IsChangingLaneTowardsBoundary);
    HOOK("0x1F48640", hook_CharacterMotor_get_CanJump, old_CharacterMotor_get_CanJump);
    HOOK("0x1F49A30", hook_CharacterMotor_get_HasMultiJumpsRemaining, old_CharacterMotor_get_HasMultiJumpsRemaining);
    HOOK("0x1F49A80", hook_Abilities_get_JumpLimit, old_Abilities_get_JumpLimit);
    HOOK("0x1F48694", hook_Abilities_get_JumpHeight, old_Abilities_get_JumpHeight);
    HOOK("0x1F48928", hook_Abilities_get_AirJumpHeight, old_Abilities_get_AirJumpHeight);
    HOOK("0x1F4CF0C", hook_Abilities_get_Gravity, old_Abilities_get_Gravity);
    HOOK("0x1F4CEFC", hook_Abilities_get_SpeedMultiplier, old_Abilities_get_SpeedMultiplier);
    HOOK("0x1F47924", hook_CharacterMotor_get_SpeedModifier, old_CharacterMotor_get_SpeedModifier);
    HOOK("0x1F493E4", hook_Abilities_get_LaneChangeDuration, old_Abilities_get_LaneChangeDuration);
    HOOK("0x1F4BFDC", hook_Abilities_get_NoLowerCollision, old_Abilities_get_NoLowerCollision);
    HOOK("0x1F4BBE8", hook_Abilities_get_NoCornerCollision, old_Abilities_get_NoCornerCollision);
    HOOK("0x1F44D88", hook_CharacterCollision_get_ColliderEnable, old_CharacterCollision_get_ColliderEnable);
    HOOK("0x1F44DA4", hook_CharacterCollision_set_ColliderEnable, old_CharacterCollision_set_ColliderEnable);
    HOOK("0x1F44F64", hook_CharacterCollision_OnControllerColliderHit, old_CharacterCollision_OnControllerColliderHit);
    HOOK("0x25C44CC", hook_PickupDetector_ShouldSkipCheckCollisions, old_PickupDetector_ShouldSkipCheckCollisions);
    HOOK("0x1F937A4", hook_ObjectDetector_Update, old_ObjectDetector_Update);

    // God Mode (Stumble & Kill)
    HOOK("0x1F89578", hook_StumbleBehaviour_Kill, old_StumbleBehaviour_Kill);
    HOOK("0x1F89368", hook_StumbleBehaviour_Stumble, old_StumbleBehaviour_Stumble);
    HOOK("0x1F87A20", hook_CharacterStumble_KillType, old_CharacterStumble_KillType);
    HOOK("0x1F87400", hook_CharacterStumble_StumbleEntity, old_CharacterStumble_StumbleEntity);
    HOOK("0x1F87524", hook_CharacterStumble_StumbleType, old_CharacterStumble_StumbleType);

    // Powerups
    HOOK("0x1F75974", hook_CharacterPower_UpdatePowers, old_CharacterPower_UpdatePowers);
    HOOK("0x1F3526C", hook_Power_UpdatePower, old_Power_UpdatePower);
    HOOK("0x1F346BC", hook_PowerConfig_GetDuration, old_PowerConfig_GetDuration);

    // Economy & Score
    HOOK("0x3DF9CAC", hook_WalletModel_GetCurrency, old_WalletModel_GetCurrency);
    HOOK("0x3DFA32C", hook_WalletModel_CanAffordObj, old_WalletModel_CanAffordObj);
    HOOK("0x3DFA368", hook_WalletModel_CanAffordType, old_WalletModel_CanAffordType);
    HOOK("0x3DF9BFC", hook_WalletModel_RemoveTypeOrigin, old_WalletModel_RemoveTypeOrigin);
    HOOK("0x3DF9D54", hook_WalletModel_RemoveCurrency, old_WalletModel_RemoveCurrency);
    HOOK("0x3DF9EF8", hook_WalletModel_RemoveCurrencyOrigin, old_WalletModel_RemoveCurrencyOrigin);
    HOOK("0x3DF9F2C", hook_WalletModel_RemoveAmountOrigin, old_WalletModel_RemoveAmountOrigin);
    HOOK("0x3DF9D84", hook_WalletModel_RemoveAmount, old_WalletModel_RemoveAmount);
    HOOK("0x255AE64", hook_CoreRunnerManager_GetAvailableKeysForUse, old_CoreRunnerManager_GetAvailableKeysForUse);
    HOOK("0x255AEE4", hook_CoreRunnerManager_ConsumeKeys, old_CoreRunnerManager_ConsumeKeys);
    HOOK("0x1FBDB1C", hook_RunSessionData_ConsumeKeysAndGetRemaining, old_RunSessionData_ConsumeKeysAndGetRemaining);
    HOOK("0x1FBD97C", hook_RunSessionData_AddCoins, old_RunSessionData_AddCoins);
    HOOK("0x25A6D78", hook_ScoreMultiplierManager_get_BaseMultiplierSum, old_ScoreMultiplierManager_get_BaseMultiplierSum);
    HOOK("0x1FBC188", hook_CoreRunMultiplier_get_TotalValue, old_CoreRunMultiplier_get_TotalValue);
    HOOK("0x255A50C", hook_CoreRunnerManager_StartRun, old_CoreRunnerManager_StartRun);
    HOOK("0x255AD54", hook_CoreRunnerManager_FinishGame, old_CoreRunnerManager_FinishGame);

    // Unlocks & Ads
    HOOK("0x23B2E44", hook_AvailableCharacter_IsSkinOwned, old_AvailableCharacter_IsSkinOwned);
    HOOK("0x23B33E0", hook_AvailableCharacter_IsOutfitLocked, old_AvailableCharacter_IsOutfitLocked);
    HOOK("0x23B3674", hook_AvailableCharacter_IsLocked, old_AvailableCharacter_IsLocked);
    HOOK("0x23B37B0", hook_AvailableCharacter_IsOutfitAvailable, old_AvailableCharacter_IsOutfitAvailable);
    HOOK("0x23B60E8", hook_CharactersManager_IsLocked, old_CharactersManager_IsLocked);
    HOOK("0x3DF7A78", hook_CharactersInventoryModel_HasOutfit, old_CharactersInventoryModel_HasOutfit);
    HOOK("0x2447F8C", hook_ItemSourceManager_IsOwnedCharacter, old_ItemSourceManager_IsOwnedCharacter);

    HOOK("0x23924B8", hook_AvailableBoard_get_IsOwned, old_AvailableBoard_get_IsOwned);
    HOOK("0x2392894", hook_AvailableBoard_IsSkinOwned, old_AvailableBoard_IsSkinOwned);
    HOOK("0x2392880", hook_AvailableBoard_IsUpgradeOwned, old_AvailableBoard_IsUpgradeOwned);
    HOOK("0x3DF70D8", hook_BoardsInventoryModel_IsOwned, old_BoardsInventoryModel_IsOwned);
    HOOK("0x3DF6850", hook_BoardsInventoryModel_HasBoardUpgrade, old_BoardsInventoryModel_HasBoardUpgrade);
    HOOK("0x2447FE4", hook_ItemSourceManager_IsOwnedBoard, old_ItemSourceManager_IsOwnedBoard);

    HOOK("0x23814E4", hook_AdPlacementsManager_ShouldShowInterstitial, old_AdPlacementsManager_ShouldShowInterstitial);
    HOOK("0x237C3F0", hook_AdPlacementsBannersController_Show, old_AdPlacementsBannersController_Show);
    HOOK("0x224EBC8", hook_AdsButtonWidget_PlayAd, old_AdsButtonWidget_PlayAd);
    HOOK("0x224CC44", hook_AdsButtonWidget_SetState, old_AdsButtonWidget_SetState);

    LOGI("Subway Surfers IL2CPP hooks installed (arm64-v8a)");
#else
    LOGW("Subway Surfers hooks skipped on non-arm64 ABI");
#endif
}
