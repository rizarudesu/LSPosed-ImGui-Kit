/*
 * Copyright (c) 2026 Rizaru-Riralabs (https://github.com/rizarudesu/LSPosed-ImGui-Kit)
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <atomic>
#include <cstdint>
#include <cstring>

// State fitur Subway Surfers yang dikontrol melalui ImGui Menu di dalam game.
namespace GameValues {
    inline bool show_menu = true;
    inline int active_tab = 0;

    // -------------------------------------------------------------------------
    // Player & Movement
    // -------------------------------------------------------------------------
    inline std::atomic<bool> feature_god_mode{false};       // Kebal tabrakan / tanpa stumble & death
    inline std::atomic<bool> feature_ghost_mode{false};     // Tembus rintangan (ColliderEnable = false)
    inline std::atomic<bool> feature_infinite_jump{false};  // Lompat udara tanpa batas
    inline std::atomic<bool> feature_high_jump{false};      // Pengali tinggi lompatan
    inline std::atomic<float> jump_multiplier{1.6f};        // 1.0x - 5.0x
    inline std::atomic<bool> feature_low_gravity{false};    // Gravitasi kustom (moon jump)
    inline std::atomic<float> gravity_multiplier{0.55f};    // 0.2x - 2.0x
    inline std::atomic<bool> feature_speed_hack{false};     // Pengali kecepatan lari karakter
    inline std::atomic<float> speed_multiplier{1.5f};       // 1.0x - 6.0x
    inline std::atomic<bool> feature_time_scale{false};     // Pengali kecepatan waktu game (Unity TimeScale)
    inline std::atomic<float> time_scale{1.5f};             // 0.25x - 4.0x
    inline std::atomic<bool> feature_fast_lane{false};      // Perpindahan jalur instan / super responsif

    // -------------------------------------------------------------------------
    // Powerups & In-Run
    // -------------------------------------------------------------------------
    inline std::atomic<bool> feature_infinite_powerups{false};          // Tahan durasi powerup aktif
    inline std::atomic<bool> infinite_powerups_include_flight{false};   // Ikut tahan durasi Jetpack
    inline std::atomic<bool> feature_powerup_duration_mult{false};      // Pengali durasi awal powerup
    inline std::atomic<float> powerup_duration_mult{3.0f};              // 1.0x - 10.0x
    inline std::atomic<bool> feature_auto_magnet{false};                // Magnet aktif otomatis saat berlari

    // -------------------------------------------------------------------------
    // Economy & Score
    // -------------------------------------------------------------------------
    inline std::atomic<bool> feature_unlimited_currency{false}; // Saldo berlimpah + belanja tanpa berkurang
    inline std::atomic<bool> feature_free_revive{false};        // Key revive gratis tanpa mengurangi key
    inline std::atomic<bool> feature_coin_multiplier{false};    // Pengali koin per pickup di dalam run
    inline std::atomic<int> coin_multiplier{10};                // 1x - 100x
    inline std::atomic<bool> feature_score_multiplier{false};   // Override skor multiplier kustom
    inline std::atomic<int> score_multiplier{100};              // 30x - 500x

    // -------------------------------------------------------------------------
    // Unlocks & Ads
    // -------------------------------------------------------------------------
    inline std::atomic<bool> feature_unlock_all_characters{false}; // Buka semua karakter & outfit
    inline std::atomic<bool> feature_unlock_all_boards{false};     // Buka semua hoverboard & upgrade
    inline std::atomic<bool> feature_no_ads{false};                // Blokir interstitial & banner ads
    inline std::atomic<bool> feature_free_rewarded_ads{false};     // Klaim rewarded ad instan tanpa menonton

    // -------------------------------------------------------------------------
    // Thread-Safe Action Queue (Render Thread -> Unity Main Thread)
    // -------------------------------------------------------------------------
    inline std::atomic<int> pending_power_spawn{0};       // PowerType enum value, 0 = none
    inline std::atomic<uint64_t> pending_add_currency{0}; // High 32 = type, Low 32 = amount
    inline std::atomic<bool> time_scale_dirty{false};
    inline std::atomic<bool> ghost_mode_dirty{false};
    inline std::atomic<bool> ghost_restore_pending{false};
    inline std::atomic<bool> game_collider_enable{true};
    inline std::atomic<int> ghost_restore_wait_frames{0};
    inline std::atomic<int> god_unstick_frames{0};

    inline void QueueAddCurrency(int32_t type, int32_t amount) {
        if (type <= 0 || amount <= 0) {
            return;
        }
        uint64_t packed = (static_cast<uint64_t>(static_cast<uint32_t>(type)) << 32) |
                          static_cast<uint64_t>(static_cast<uint32_t>(amount));
        pending_add_currency.store(packed, std::memory_order_release);
    }

    // Captured runtime pointers (thread-safe status indicators for UI)
    inline std::atomic<void *> cached_wallet_model{nullptr};
    inline std::atomic<void *> cached_character_motor{nullptr};
    inline std::atomic<void *> cached_character_power{nullptr};
    inline std::atomic<void *> cached_pickup_detector{nullptr};
    inline std::atomic<bool> motor_ready{false};
    inline std::atomic<bool> power_ready{false};
    inline std::atomic<bool> wallet_ready{false};
    inline std::atomic<bool> in_active_run{false};

    // UI Toast Feedback
    inline char toast_message[128] = "";
    inline float toast_timer = 0.0f;

    inline void ShowToast(const char *msg, float duration = 2.4f) {
        if (msg == nullptr) {
            return;
        }
        std::snprintf(toast_message, sizeof(toast_message), "%s", msg);
        toast_timer = duration;
    }

    inline int ActiveFeatureCount() {
        int count = 0;
        if (feature_god_mode) ++count;
        if (feature_ghost_mode) ++count;
        if (feature_infinite_jump) ++count;
        if (feature_high_jump) ++count;
        if (feature_low_gravity) ++count;
        if (feature_speed_hack) ++count;
        if (feature_time_scale) ++count;
        if (feature_fast_lane) ++count;
        if (feature_infinite_powerups) ++count;
        if (feature_powerup_duration_mult) ++count;
        if (feature_auto_magnet) ++count;
        if (feature_unlimited_currency) ++count;
        if (feature_free_revive) ++count;
        if (feature_coin_multiplier) ++count;
        if (feature_score_multiplier) ++count;
        if (feature_unlock_all_characters) ++count;
        if (feature_unlock_all_boards) ++count;
        if (feature_no_ads) ++count;
        if (feature_free_rewarded_ads) ++count;
        return count;
    }

    inline void ResetAll() {
        feature_god_mode = false;
        feature_ghost_mode = false;
        feature_infinite_jump = false;
        feature_high_jump = false;
        jump_multiplier = 1.6f;
        feature_low_gravity = false;
        gravity_multiplier = 0.55f;
        feature_speed_hack = false;
        speed_multiplier = 1.5f;
        feature_time_scale = false;
        time_scale = 1.5f;
        feature_fast_lane = false;
        feature_infinite_powerups = false;
        infinite_powerups_include_flight = false;
        feature_powerup_duration_mult = false;
        powerup_duration_mult = 3.0f;
        feature_auto_magnet = false;
        feature_unlimited_currency = false;
        feature_free_revive = false;
        feature_coin_multiplier = false;
        coin_multiplier = 10;
        feature_score_multiplier = false;
        score_multiplier = 100;
        feature_unlock_all_characters = false;
        feature_unlock_all_boards = false;
        feature_no_ads = false;
        feature_free_rewarded_ads = false;

        ghost_mode_dirty.store(true);
        ghost_restore_pending.store(true);
        ghost_restore_wait_frames.store(0);
        god_unstick_frames.store(0);
        time_scale_dirty.store(true);
        ShowToast("All features reset to default");
    }

    inline void ApplyPresetGodRunner() {
        ResetAll();
        feature_god_mode = true;
        feature_ghost_mode = false;
        feature_infinite_jump = true;
        feature_fast_lane = true;
        feature_auto_magnet = true;
        feature_free_revive = true;
        feature_no_ads = true;
        ShowToast("Preset: God Runner activated");
    }

    inline void ApplyPresetCoinFarmer() {
        ResetAll();
        feature_god_mode = true;
        feature_ghost_mode = false;
        feature_auto_magnet = true;
        feature_infinite_powerups = true;
        feature_coin_multiplier = true;
        coin_multiplier = 25;
        feature_score_multiplier = true;
        score_multiplier = 150;
        feature_no_ads = true;
        feature_free_rewarded_ads = true;
        ShowToast("Preset: Coin Farmer activated");
    }

    inline void ApplyPresetMaxChaos() {
        // Ghost Mode dan God Mode saling menonaktifkan; pilih Ghost Mode untuk no-clip + kebal stumble.
        feature_god_mode = false;
        feature_ghost_mode = true;
        feature_infinite_jump = true;
        feature_high_jump = true;
        jump_multiplier = 2.4f;
        feature_low_gravity = true;
        gravity_multiplier = 0.5f;
        feature_speed_hack = true;
        speed_multiplier = 2.5f;
        feature_fast_lane = true;
        feature_infinite_powerups = true;
        feature_auto_magnet = true;
        feature_unlimited_currency = true;
        feature_free_revive = true;
        feature_coin_multiplier = true;
        coin_multiplier = 50;
        feature_score_multiplier = true;
        score_multiplier = 300;
        feature_unlock_all_characters = true;
        feature_unlock_all_boards = true;
        feature_no_ads = true;
        feature_free_rewarded_ads = true;
        ghost_restore_pending.store(false);
        ghost_mode_dirty.store(true);
        ShowToast("Preset: Max Chaos activated");
    }
}
