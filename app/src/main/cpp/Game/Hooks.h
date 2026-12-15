#pragma once

#include <algorithm>
#include <cstdint>

// Seluruh RVA berasal dari dump.cs (arm64-v8a).
#if defined(__aarch64__)

namespace {

// ============================================================================
// 1. Unity Main Thread Tick & TimeScale
// ============================================================================
inline void (*old_UnityTimeManager_Update)(void *instance, const void *method) = nullptr;
inline void hook_UnityTimeManager_Update(void *instance, const void *method) {
    old_UnityTimeManager_Update(instance, method);

    // Proses antrean inject currency persisten secara aman di Unity Main Thread
    void *wallet = GameValues::cached_wallet_model.load();
    int currencyType = GameValues::pending_add_currency_type.load();
    if (wallet != nullptr && currencyType != 0 && WalletModel_AddCurrency.isValid()) {
        int type = GameValues::pending_add_currency_type.exchange(0);
        int amount = GameValues::pending_add_currency_amount.exchange(0);
        if (type != 0 && amount > 0) {
            WalletModel_AddCurrency(wallet, type, amount, 0, 0, nullptr);
        }
    }

    // Sinkronisasi TimeScale ketika slider / toggle diubah saat game tidak pause
    if (GameValues::time_scale_dirty.exchange(false) &&
        Time_get_timeScale.isValid() &&
        Time_set_timeScale.isValid()) {
        float current = Time_get_timeScale(nullptr);
        if (current > 0.01f) {
            float target = GameValues::feature_time_scale ? GameValues::time_scale : 1.0f;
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
inline void (*old_CharacterMotor_UpdateMovement)(void *instance, const void *method) = nullptr;
inline void hook_CharacterMotor_UpdateMovement(void *instance, const void *method) {
    if (instance != nullptr) {
        GameValues::cached_character_motor.store(instance);
        GameValues::motor_ready.store(true);
        GameValues::in_active_run.store(true);

        if (GameValues::ghost_mode_dirty.exchange(false) && CharacterMotor_set_ColliderEnable.isValid()) {
            CharacterMotor_set_ColliderEnable(instance, !GameValues::feature_ghost_mode, nullptr);
        } else if (GameValues::feature_ghost_mode && CharacterMotor_set_ColliderEnable.isValid()) {
            CharacterMotor_set_ColliderEnable(instance, false, nullptr);
        }
    }
    old_CharacterMotor_UpdateMovement(instance, method);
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
    if (GameValues::feature_god_mode) {
        return;
    }
    old_StumbleBehaviour_Kill(instance, deathCause, method);
}

inline void (*old_StumbleBehaviour_Stumble)(void *instance, void *deathCause, const void *method) = nullptr;
inline void hook_StumbleBehaviour_Stumble(void *instance, void *deathCause, const void *method) {
    if (GameValues::feature_god_mode) {
        return;
    }
    old_StumbleBehaviour_Stumble(instance, deathCause, method);
}

inline void (*old_CharacterStumble_KillType)(void *instance, int32_t stumbleType, const void *method) = nullptr;
inline void hook_CharacterStumble_KillType(void *instance, int32_t stumbleType, const void *method) {
    if (GameValues::feature_god_mode) {
        return;
    }
    old_CharacterStumble_KillType(instance, stumbleType, method);
}

inline void (*old_CharacterStumble_StumbleEntity)(void *instance, int32_t group, int32_t entityType, const void *method) = nullptr;
inline void hook_CharacterStumble_StumbleEntity(void *instance, int32_t group, int32_t entityType, const void *method) {
    if (GameValues::feature_god_mode) {
        return;
    }
    old_CharacterStumble_StumbleEntity(instance, group, entityType, method);
}

inline void (*old_CharacterStumble_StumbleType)(void *instance, int32_t group, int32_t stumbleType, const void *method) = nullptr;
inline void hook_CharacterStumble_StumbleType(void *instance, int32_t group, int32_t stumbleType, const void *method) {
    if (GameValues::feature_god_mode) {
        return;
    }
    old_CharacterStumble_StumbleType(instance, group, stumbleType, method);
}

inline bool (*old_CharacterCollision_get_ColliderEnable)(void *instance, const void *method) = nullptr;
inline bool hook_CharacterCollision_get_ColliderEnable(void *instance, const void *method) {
    if (GameValues::feature_ghost_mode) {
        return false;
    }
    return old_CharacterCollision_get_ColliderEnable(instance, method);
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
        coins *= GameValues::coin_multiplier;
    }
    old_RunSessionData_AddCoins(instance, coins, method);
}

inline int32_t (*old_ScoreMultiplierManager_get_BaseMultiplierSum)(void *instance, const void *method) = nullptr;
inline int32_t hook_ScoreMultiplierManager_get_BaseMultiplierSum(void *instance, const void *method) {
    int32_t orig = old_ScoreMultiplierManager_get_BaseMultiplierSum(instance, method);
    if (GameValues::feature_score_multiplier) {
        return std::max(orig, GameValues::score_multiplier);
    }
    return orig;
}

inline int32_t (*old_CoreRunMultiplier_get_TotalValue)(void *instance, const void *method) = nullptr;
inline int32_t hook_CoreRunMultiplier_get_TotalValue(void *instance, const void *method) {
    int32_t orig = old_CoreRunMultiplier_get_TotalValue(instance, method);
    if (GameValues::feature_score_multiplier) {
        return std::max(orig, GameValues::score_multiplier);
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

inline bool (*old_ItemSourceManager_IsCharacterOwned)(void *instance, void *charOutfitId, const void *method) = nullptr;
inline bool hook_ItemSourceManager_IsCharacterOwned(void *instance, void *charOutfitId, const void *method) {
    if (GameValues::feature_unlock_all_characters) return true;
    return old_ItemSourceManager_IsCharacterOwned(instance, charOutfitId, method);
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

inline bool (*old_ItemSourceManager_IsBoardOwned)(void *instance, void *boardUpgradeId, const void *method) = nullptr;
inline bool hook_ItemSourceManager_IsBoardOwned(void *instance, void *boardUpgradeId, const void *method) {
    if (GameValues::feature_unlock_all_boards) return true;
    return old_ItemSourceManager_IsBoardOwned(instance, boardUpgradeId, method);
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
    HOOK("0x240DDE4", hook_UnityTimeManager_Update, old_UnityTimeManager_Update);
    HOOK("0x450C624", hook_Time_set_timeScale, old_Time_set_timeScale);

    // Player & Physics
    HOOK("0x1F49E90", hook_CharacterMotor_UpdateMovement, old_CharacterMotor_UpdateMovement);
    HOOK("0x1F484C8", hook_CharacterMotor_get_CanJump, old_CharacterMotor_get_CanJump);
    HOOK("0x1F498B8", hook_CharacterMotor_get_HasMultiJumpsRemaining, old_CharacterMotor_get_HasMultiJumpsRemaining);
    HOOK("0x1F49908", hook_Abilities_get_JumpLimit, old_Abilities_get_JumpLimit);
    HOOK("0x1F4851C", hook_Abilities_get_JumpHeight, old_Abilities_get_JumpHeight);
    HOOK("0x1F487B0", hook_Abilities_get_AirJumpHeight, old_Abilities_get_AirJumpHeight);
    HOOK("0x1F4CD94", hook_Abilities_get_Gravity, old_Abilities_get_Gravity);
    HOOK("0x1F4CD84", hook_Abilities_get_SpeedMultiplier, old_Abilities_get_SpeedMultiplier);
    HOOK("0x1F477AC", hook_CharacterMotor_get_SpeedModifier, old_CharacterMotor_get_SpeedModifier);
    HOOK("0x1F4926C", hook_Abilities_get_LaneChangeDuration, old_Abilities_get_LaneChangeDuration);
    HOOK("0x1F4BE64", hook_Abilities_get_NoLowerCollision, old_Abilities_get_NoLowerCollision);
    HOOK("0x1F4BA70", hook_Abilities_get_NoCornerCollision, old_Abilities_get_NoCornerCollision);
    HOOK("0x1F44C10", hook_CharacterCollision_get_ColliderEnable, old_CharacterCollision_get_ColliderEnable);

    // God Mode (Stumble & Kill)
    HOOK("0x1F893DC", hook_StumbleBehaviour_Kill, old_StumbleBehaviour_Kill);
    HOOK("0x1F891CC", hook_StumbleBehaviour_Stumble, old_StumbleBehaviour_Stumble);
    HOOK("0x1F87884", hook_CharacterStumble_KillType, old_CharacterStumble_KillType);
    HOOK("0x1F87264", hook_CharacterStumble_StumbleEntity, old_CharacterStumble_StumbleEntity);
    HOOK("0x1F87388", hook_CharacterStumble_StumbleType, old_CharacterStumble_StumbleType);

    // Powerups
    HOOK("0x1F757D8", hook_CharacterPower_UpdatePowers, old_CharacterPower_UpdatePowers);
    HOOK("0x1F350F4", hook_Power_UpdatePower, old_Power_UpdatePower);
    HOOK("0x1F34544", hook_PowerConfig_GetDuration, old_PowerConfig_GetDuration);

    // Economy & Score
    HOOK("0x3DF96C0", hook_WalletModel_GetCurrency, old_WalletModel_GetCurrency);
    HOOK("0x3DF9D40", hook_WalletModel_CanAffordObj, old_WalletModel_CanAffordObj);
    HOOK("0x3DF9D7C", hook_WalletModel_CanAffordType, old_WalletModel_CanAffordType);
    HOOK("0x3DF9610", hook_WalletModel_RemoveTypeOrigin, old_WalletModel_RemoveTypeOrigin);
    HOOK("0x3DF9768", hook_WalletModel_RemoveCurrency, old_WalletModel_RemoveCurrency);
    HOOK("0x3DF990C", hook_WalletModel_RemoveCurrencyOrigin, old_WalletModel_RemoveCurrencyOrigin);
    HOOK("0x3DF9940", hook_WalletModel_RemoveAmountOrigin, old_WalletModel_RemoveAmountOrigin);
    HOOK("0x3DF9798", hook_WalletModel_RemoveAmount, old_WalletModel_RemoveAmount);
    HOOK("0x255A8FC", hook_CoreRunnerManager_GetAvailableKeysForUse, old_CoreRunnerManager_GetAvailableKeysForUse);
    HOOK("0x255A97C", hook_CoreRunnerManager_ConsumeKeys, old_CoreRunnerManager_ConsumeKeys);
    HOOK("0x1FBD980", hook_RunSessionData_ConsumeKeysAndGetRemaining, old_RunSessionData_ConsumeKeysAndGetRemaining);
    HOOK("0x1FBD7E0", hook_RunSessionData_AddCoins, old_RunSessionData_AddCoins);
    HOOK("0x25A6858", hook_ScoreMultiplierManager_get_BaseMultiplierSum, old_ScoreMultiplierManager_get_BaseMultiplierSum);
    HOOK("0x1FBBFEC", hook_CoreRunMultiplier_get_TotalValue, old_CoreRunMultiplier_get_TotalValue);
    HOOK("0x2559FA4", hook_CoreRunnerManager_StartRun, old_CoreRunnerManager_StartRun);
    HOOK("0x255A7EC", hook_CoreRunnerManager_FinishGame, old_CoreRunnerManager_FinishGame);

    // Unlocks & Ads
    HOOK("0x23B28DC", hook_AvailableCharacter_IsSkinOwned, old_AvailableCharacter_IsSkinOwned);
    HOOK("0x23B2E78", hook_AvailableCharacter_IsOutfitLocked, old_AvailableCharacter_IsOutfitLocked);
    HOOK("0x23B310C", hook_AvailableCharacter_IsLocked, old_AvailableCharacter_IsLocked);
    HOOK("0x23B3248", hook_AvailableCharacter_IsOutfitAvailable, old_AvailableCharacter_IsOutfitAvailable);
    HOOK("0x23B5B80", hook_CharactersManager_IsLocked, old_CharactersManager_IsLocked);
    HOOK("0x3DF748C", hook_CharactersInventoryModel_HasOutfit, old_CharactersInventoryModel_HasOutfit);
    HOOK("0x2447A24", hook_ItemSourceManager_IsCharacterOwned, old_ItemSourceManager_IsCharacterOwned);

    HOOK("0x2391F50", hook_AvailableBoard_get_IsOwned, old_AvailableBoard_get_IsOwned);
    HOOK("0x239232C", hook_AvailableBoard_IsSkinOwned, old_AvailableBoard_IsSkinOwned);
    HOOK("0x2392318", hook_AvailableBoard_IsUpgradeOwned, old_AvailableBoard_IsUpgradeOwned);
    HOOK("0x3DF6AEC", hook_BoardsInventoryModel_IsOwned, old_BoardsInventoryModel_IsOwned);
    HOOK("0x3DF6264", hook_BoardsInventoryModel_HasBoardUpgrade, old_BoardsInventoryModel_HasBoardUpgrade);
    HOOK("0x2447A7C", hook_ItemSourceManager_IsBoardOwned, old_ItemSourceManager_IsBoardOwned);

    HOOK("0x2380F7C", hook_AdPlacementsManager_ShouldShowInterstitial, old_AdPlacementsManager_ShouldShowInterstitial);
    HOOK("0x237BEC8", hook_AdPlacementsBannersController_Show, old_AdPlacementsBannersController_Show);
    HOOK("0x224E6A0", hook_AdsButtonWidget_PlayAd, old_AdsButtonWidget_PlayAd);
    HOOK("0x224C71C", hook_AdsButtonWidget_SetState, old_AdsButtonWidget_SetState);

    LOGI("Subway Surfers IL2CPP hooks installed (arm64-v8a)");
#else
    LOGW("Subway Surfers hooks skipped on non-arm64 ABI");
#endif
}
