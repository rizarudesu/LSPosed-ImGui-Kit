/*
 * Copyright (c) 2026 Rizaru-Riralabs (https://github.com/rizarudesu/LSPosed-ImGui-Kit)
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <imgui.h>
#include "MenuTheme.h"
#include "MenuWidgets.h"

namespace {
inline float g_lastUiScale = 0.0f;
}

inline void SetupImGui() {
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();

    ImGuiIO &io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.DisplaySize = ImVec2(static_cast<float>(glWidth), static_cast<float>(glHeight));

    ImGui_ImplOpenGL3_Init("#version 100");
    g_lastUiScale = MenuTheme::GetUiScale(io.DisplaySize.x, io.DisplaySize.y);
    MenuTheme::ApplyStyle(g_lastUiScale);
}

inline void EnsureResponsiveScale() {
    ImGuiIO &io = ImGui::GetIO();
    float s = MenuTheme::GetUiScale(io.DisplaySize.x, io.DisplaySize.y);
    if (std::abs(s - g_lastUiScale) > 0.05f) {
        g_lastUiScale = s;
        MenuTheme::ApplyStyle(s);
    }
}

inline void DrawStaticWatermark(float s) {
    ImGuiIO &io = ImGui::GetIO();
    if (io.DisplaySize.x <= 0.0f || io.DisplaySize.y <= 0.0f) return;

    const char *watermark = "Rizaru-Riralabs | LSPosed-ImGui-Kit";
    float fontSize = ImGui::GetFontSize() * 0.78f;
    ImVec2 pos(14.0f * s, io.DisplaySize.y - 22.0f * s);
    ImDrawList *bg = ImGui::GetBackgroundDrawList();
    bg->AddText(ImGui::GetFont(), fontSize, ImVec2(pos.x + 1.0f, pos.y + 1.0f), IM_COL32(0, 0, 0, 150), watermark);
    bg->AddText(ImGui::GetFont(), fontSize, pos, IM_COL32(230, 240, 255, 165), watermark);
}

inline void DrawMinimizedPill(float s) {
    ImGuiIO &io = ImGui::GetIO();
    ImGui::SetNextWindowPos(ImVec2(14.0f * s, 44.0f * s), ImGuiCond_FirstUseEver);

    ImGuiWindowFlags pillFlags = ImGuiWindowFlags_NoResize |
                                 ImGuiWindowFlags_AlwaysAutoResize |
                                 ImGuiWindowFlags_NoCollapse |
                                 ImGuiWindowFlags_NoTitleBar |
                                 ImGuiWindowFlags_NoScrollbar;

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(10.0f * s, 7.0f * s));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 22.0f * s);
    ImGui::PushStyleColor(ImGuiCol_WindowBg, MenuTheme::ToVec4(MenuTheme::ColHeaderBg()));
    ImGui::PushStyleColor(ImGuiCol_Border, MenuTheme::ToVec4(MenuTheme::ColCyan()));

    if (ImGui::Begin("##SubwayModPill", nullptr, pillFlags)) {
        int activeCount = GameValues::ActiveFeatureCount();
        char pillLabel[48];
        if (activeCount > 0) {
            std::snprintf(pillLabel, sizeof(pillLabel), "  RIZARU MOD  [%d]", activeCount);
        } else {
            std::snprintf(pillLabel, sizeof(pillLabel), "  RIZARU MOD");
        }

        ImDrawList *dl = ImGui::GetWindowDrawList();
        ImVec2 pos = ImGui::GetCursorScreenPos();
        ImVec2 txtSz = ImGui::CalcTextSize(pillLabel);
        float btnW = txtSz.x + 18.0f * s;
        float btnH = (std::max)(txtSz.y + 8.0f * s, 26.0f * s);

        if (ImGui::InvisibleButton("##pill_open", ImVec2(btnW, btnH))) {
            GameValues::show_menu = true;
        }

        ImU32 dotCol = activeCount > 0 ? MenuTheme::ColEmerald() : MenuTheme::ColCyan();
        dl->AddCircleFilled(ImVec2(pos.x + 8.0f * s, pos.y + btnH * 0.5f), 4.2f * s, dotCol);
        dl->AddText(
            ImVec2(pos.x + 12.0f * s, pos.y + (btnH - txtSz.y) * 0.5f),
            MenuTheme::ColTextPrimary(),
            pillLabel
        );

        // Keep pill inside viewport
        ImVec2 winPos = ImGui::GetWindowPos();
        ImVec2 winSz = ImGui::GetWindowSize();
        float clampedX = std::clamp(winPos.x, 4.0f, (std::max)(4.0f, io.DisplaySize.x - winSz.x - 4.0f));
        float clampedY = std::clamp(winPos.y, 4.0f, (std::max)(4.0f, io.DisplaySize.y - winSz.y - 4.0f));
        if (clampedX != winPos.x || clampedY != winPos.y) {
            ImGui::SetWindowPos(ImVec2(clampedX, clampedY));
        }
    }
    ImGui::End();
    ImGui::PopStyleColor(2);
    ImGui::PopStyleVar(2);
}

inline void DrawHeader(float s) {
    ImDrawList *dl = ImGui::GetWindowDrawList();
    ImVec2 p = ImGui::GetCursorScreenPos();
    float availW = ImGui::GetContentRegionAvail().x;
    float headerH = 44.0f * s;

    dl->AddRectFilled(p, ImVec2(p.x + availW, p.y + headerH), MenuTheme::ColHeaderBg(), 10.0f * s);
    dl->AddRect(p, ImVec2(p.x + availW, p.y + headerH), MenuTheme::ColBorder(), 10.0f * s, 0, 1.0f * s);

    // Accent badge on left
    dl->AddCircleFilled(ImVec2(p.x + 14.0f * s, p.y + headerH * 0.5f), 5.0f * s, MenuTheme::ColCyan());
    dl->AddCircleFilled(ImVec2(p.x + 14.0f * s, p.y + headerH * 0.5f), 2.3f * s, MenuTheme::ColTextPrimary());

    float titleY = p.y + 6.0f * s;
    dl->AddText(ImVec2(p.x + 26.0f * s, titleY), MenuTheme::ColTextPrimary(), "SUBWAY SURFERS | Rizaru-Riralabs");

    bool inRun = GameValues::in_active_run.load();
    char subBuf[64];
    std::snprintf(
        subBuf,
        sizeof(subBuf),
        "%s  |  %.0f FPS  |  ARM64",
        inRun ? "IN-RUN" : "MENU",
        ImGui::GetIO().Framerate
    );
    dl->AddText(
        ImGui::GetFont(),
        ImGui::GetFontSize() * 0.78f,
        ImVec2(p.x + 26.0f * s, titleY + ImGui::GetTextLineHeight() * 0.96f),
        inRun ? MenuTheme::ColEmerald() : MenuTheme::ColTextMuted(),
        subBuf
    );

    // Minimize button on right
    float minW = 68.0f * s;
    float minH = 28.0f * s;
    ImGui::SetCursorScreenPos(ImVec2(p.x + availW - minW - 8.0f * s, p.y + (headerH - minH) * 0.5f));
    if (MenuWidgets::ActionButton("HIDE", ImVec2(minW, minH), MenuTheme::ColCoral(), s)) {
        GameValues::show_menu = false;
    }

    ImGui::SetCursorScreenPos(ImVec2(p.x, p.y + headerH + 6.0f * s));
}

inline void DrawTabPlayer(float s) {
    if (MenuWidgets::BeginCard("##card_survivability", s)) {
        MenuWidgets::DrawSectionHeader("SURVIVABILITY", MenuTheme::ColCoral(), s);
        if (MenuWidgets::ToggleSwitch(
                "God Mode",
                "Kebal kereta, penghalang & tanpa stumble",
                &GameValues::feature_god_mode,
                MenuTheme::ColCoral(),
                s)) {
            if (GameValues::feature_god_mode && GameValues::feature_ghost_mode) {
                GameValues::feature_ghost_mode = false;
                GameValues::ghost_mode_dirty.store(true);
                GameValues::ghost_restore_pending.store(true);
                GameValues::ShowToast("God Mode ON - Ghost Mode dinonaktifkan");
            }
        }
        if (MenuWidgets::ToggleSwitch(
                "Ghost Mode (No Clip)",
                "Tembus palang & kereta, item tetap terambil",
                &GameValues::feature_ghost_mode,
                MenuTheme::ColCyan(),
                s)) {
            GameValues::ghost_mode_dirty.store(true);
            if (GameValues::feature_ghost_mode) {
                GameValues::ghost_restore_pending.store(false);
                if (GameValues::feature_god_mode) {
                    GameValues::feature_god_mode = false;
                    GameValues::ShowToast("Ghost Mode ON - God Mode dinonaktifkan");
                }
            } else {
                GameValues::ghost_restore_pending.store(true);
            }
        }
        MenuWidgets::ToggleSwitch(
            "Fast Lane Switch",
            "Perpindahan jalur lebih responsif & instan",
            &GameValues::feature_fast_lane,
            MenuTheme::ColCyan(),
            s
        );
    }
    MenuWidgets::EndCard();

    ImGui::Dummy(ImVec2(0.0f, 3.0f * s));

    if (MenuWidgets::BeginCard("##card_movement", s)) {
        MenuWidgets::DrawSectionHeader("MOVEMENT & PHYSICS", MenuTheme::ColCyan(), s);
        MenuWidgets::ToggleSwitch(
            "Infinite Air Jump",
            "Lompat di udara tanpa batas (multi-jump)",
            &GameValues::feature_infinite_jump,
            MenuTheme::ColCyan(),
            s
        );
        MenuWidgets::ToggleSwitch(
            "High Jump",
            "Tingkatkan tinggi lompatan & air jump",
            &GameValues::feature_high_jump,
            MenuTheme::ColEmerald(),
            s
        );
        if (GameValues::feature_high_jump) {
            MenuWidgets::StepperSliderFloat(
                "Jump Multiplier",
                &GameValues::jump_multiplier,
                1.0f,
                5.0f,
                0.2f,
                "%.1fx",
                MenuTheme::ColEmerald(),
                s
            );
        }

        MenuWidgets::ToggleSwitch(
            "Low Gravity",
            "Efek melayang / moon jump di udara",
            &GameValues::feature_low_gravity,
            MenuTheme::ColViolet(),
            s
        );
        if (GameValues::feature_low_gravity) {
            MenuWidgets::StepperSliderFloat(
                "Gravity Scale",
                &GameValues::gravity_multiplier,
                0.20f,
                2.0f,
                0.05f,
                "%.2fx",
                MenuTheme::ColViolet(),
                s
            );
        }

        MenuWidgets::ToggleSwitch(
            "Run Speed Hack",
            "Percepat laju lari karakter di jalur",
            &GameValues::feature_speed_hack,
            MenuTheme::ColGold(),
            s
        );
        if (GameValues::feature_speed_hack) {
            MenuWidgets::StepperSliderFloat(
                "Run Speed",
                &GameValues::speed_multiplier,
                1.0f,
                6.0f,
                0.25f,
                "%.2fx",
                MenuTheme::ColGold(),
                s
            );
        }

        if (MenuWidgets::ToggleSwitch(
                "Game TimeScale",
                "Slow-motion atau turbo kecepatan waktu",
                &GameValues::feature_time_scale,
                MenuTheme::ColCyan(),
                s)) {
            GameValues::time_scale_dirty.store(true);
        }
        if (GameValues::feature_time_scale) {
            if (MenuWidgets::StepperSliderFloat(
                    "TimeScale",
                    &GameValues::time_scale,
                    0.25f,
                    4.0f,
                    0.25f,
                    "%.2fx",
                    MenuTheme::ColCyan(),
                    s)) {
                GameValues::time_scale_dirty.store(true);
            }
        }
    }
    MenuWidgets::EndCard();
}

inline void DrawTabPowers(float s) {
    if (MenuWidgets::BeginCard("##card_power_mods", s)) {
        MenuWidgets::DrawSectionHeader("POWERUP MODIFIERS", MenuTheme::ColEmerald(), s);
        MenuWidgets::ToggleSwitch(
            "Infinite Powerups",
            "Tahan durasi powerup tetap aktif",
            &GameValues::feature_infinite_powerups,
            MenuTheme::ColEmerald(),
            s
        );
        if (GameValues::feature_infinite_powerups) {
            MenuWidgets::ToggleSwitch(
                "Include Jetpack Flight",
                "Ikut tahan durasi Jetpack (matikan untuk turun)",
                &GameValues::infinite_powerups_include_flight,
                MenuTheme::ColCoral(),
                s
            );
        }
        MenuWidgets::ToggleSwitch(
            "Powerup Duration Boost",
            "Perpanjang durasi dasar setiap powerup",
            &GameValues::feature_powerup_duration_mult,
            MenuTheme::ColCyan(),
            s
        );
        if (GameValues::feature_powerup_duration_mult) {
            MenuWidgets::StepperSliderFloat(
                "Duration Mult",
                &GameValues::powerup_duration_mult,
                1.0f,
                10.0f,
                0.5f,
                "%.1fx",
                MenuTheme::ColCyan(),
                s
            );
        }
        MenuWidgets::ToggleSwitch(
            "Auto Coin Magnet",
            "Aktifkan Magnet otomatis selama berlari",
            &GameValues::feature_auto_magnet,
            MenuTheme::ColGold(),
            s
        );
    }
    MenuWidgets::EndCard();

    ImGui::Dummy(ImVec2(0.0f, 3.0f * s));

    if (MenuWidgets::BeginCard("##card_power_spawn", s)) {
        MenuWidgets::DrawSectionHeader("INSTANT SPAWN (IN-RUN)", MenuTheme::ColGold(), s);
        float availW = ImGui::GetContentRegionAvail().x;
        float gap = 6.0f * s;
        float btnW = (availW - gap) * 0.5f;
        float btnH = 34.0f * s;

        auto spawnBtn = [&](const char *name, int powerType, ImU32 col, bool sameLine) {
            if (sameLine) ImGui::SameLine(0.0f, gap);
            if (MenuWidgets::ActionButton(name, ImVec2(btnW, btnH), col, s)) {
                if (GameValues::power_ready.load()) {
                    GameValues::pending_power_spawn.store(powerType);
                    char buf[64];
                    std::snprintf(buf, sizeof(buf), "Spawned: %s", name);
                    GameValues::ShowToast(buf);
                } else {
                    GameValues::ShowToast("Start a run first to spawn powerups");
                }
            }
        };

        spawnBtn("Jetpack", 101, MenuTheme::ColCoral(), false);
        spawnBtn("Coin Magnet", 102, MenuTheme::ColGold(), true);
        spawnBtn("Super Sneakers", 103, MenuTheme::ColEmerald(), false);
        spawnBtn("2x Score", 104, MenuTheme::ColCyan(), true);
        spawnBtn("Hoverboard", 1, MenuTheme::ColViolet(), false);
        spawnBtn("Shield", 303, MenuTheme::ColCyan(), true);

        if (MenuWidgets::ActionButton("Headstart Boost", ImVec2(availW, btnH), MenuTheme::ColGold(), s)) {
            if (GameValues::power_ready.load()) {
                GameValues::pending_power_spawn.store(301);
                GameValues::ShowToast("Spawned: Headstart");
            } else {
                GameValues::ShowToast("Start a run first to spawn powerups");
            }
        }
    }
    MenuWidgets::EndCard();
}

inline void DrawTabEconomy(float s) {
    if (MenuWidgets::BeginCard("##card_wallet", s)) {
        MenuWidgets::DrawSectionHeader("WALLET & REVIVE", MenuTheme::ColGold(), s);
        MenuWidgets::ToggleSwitch(
            "Unlimited Wallet",
            "Saldo 99M+ & belanja tidak mengurangi saldo",
            &GameValues::feature_unlimited_currency,
            MenuTheme::ColGold(),
            s
        );
        MenuWidgets::ToggleSwitch(
            "Free Key Revive",
            "Revive saat tabrakan tanpa mengurangi Keys",
            &GameValues::feature_free_revive,
            MenuTheme::ColEmerald(),
            s
        );
    }
    MenuWidgets::EndCard();

    ImGui::Dummy(ImVec2(0.0f, 3.0f * s));

    if (MenuWidgets::BeginCard("##card_multipliers", s)) {
        MenuWidgets::DrawSectionHeader("RUN MULTIPLIERS", MenuTheme::ColCyan(), s);
        MenuWidgets::ToggleSwitch(
            "Coin Pickup Multiplier",
            "Gandakan koin yang didapat di dalam run",
            &GameValues::feature_coin_multiplier,
            MenuTheme::ColGold(),
            s
        );
        if (GameValues::feature_coin_multiplier) {
            MenuWidgets::StepperSliderInt(
                "Coin Mult",
                &GameValues::coin_multiplier,
                1,
                100,
                5,
                "%dx",
                MenuTheme::ColGold(),
                s
            );
        }

        MenuWidgets::ToggleSwitch(
            "Custom Score Multiplier",
            "Override base & run score multiplier",
            &GameValues::feature_score_multiplier,
            MenuTheme::ColCyan(),
            s
        );
        if (GameValues::feature_score_multiplier) {
            MenuWidgets::StepperSliderInt(
                "Score Mult",
                &GameValues::score_multiplier,
                30,
                500,
                10,
                "%dx",
                MenuTheme::ColCyan(),
                s
            );
        }
    }
    MenuWidgets::EndCard();

    ImGui::Dummy(ImVec2(0.0f, 3.0f * s));

    if (MenuWidgets::BeginCard("##card_inject", s)) {
        MenuWidgets::DrawSectionHeader("INJECT PERSISTENT CURRENCY", MenuTheme::ColEmerald(), s);
        float availW = ImGui::GetContentRegionAvail().x;
        float gap = 6.0f * s;
        float btnW = (availW - gap) * 0.5f;
        float btnH = 34.0f * s;

        auto injectBtn = [&](const char *label, int type, int amount, ImU32 col, bool sameLine) {
            if (sameLine) ImGui::SameLine(0.0f, gap);
            if (MenuWidgets::ActionButton(label, ImVec2(btnW, btnH), col, s)) {
                if (GameValues::wallet_ready.load()) {
                    GameValues::QueueAddCurrency(type, amount);
                    char buf[64];
                    std::snprintf(buf, sizeof(buf), "Added %s", label);
                    GameValues::ShowToast(buf);
                } else {
                    GameValues::ShowToast("Wallet not loaded yet");
                }
            }
        };

        injectBtn("+100K Coins", 1, 100000, MenuTheme::ColGold(), false);
        injectBtn("+500 Keys", 2, 500, MenuTheme::ColCyan(), true);
        injectBtn("+100 Boards", 3, 100, MenuTheme::ColViolet(), false);
        injectBtn("+100 Boosters", 5, 100, MenuTheme::ColEmerald(), true);
    }
    MenuWidgets::EndCard();
}

inline void DrawTabUnlocks(float s) {
    if (MenuWidgets::BeginCard("##card_unlocks", s)) {
        MenuWidgets::DrawSectionHeader("CHARACTERS & BOARDS", MenuTheme::ColViolet(), s);
        MenuWidgets::ToggleSwitch(
            "Unlock All Characters",
            "Buka seluruh karakter & outfit di koleksi",
            &GameValues::feature_unlock_all_characters,
            MenuTheme::ColViolet(),
            s
        );
        MenuWidgets::ToggleSwitch(
            "Unlock All Hoverboards",
            "Buka seluruh hoverboard & upgrade board",
            &GameValues::feature_unlock_all_boards,
            MenuTheme::ColCyan(),
            s
        );
    }
    MenuWidgets::EndCard();

    ImGui::Dummy(ImVec2(0.0f, 3.0f * s));

    if (MenuWidgets::BeginCard("##card_ads", s)) {
        MenuWidgets::DrawSectionHeader("ADS BYPASS", MenuTheme::ColEmerald(), s);
        MenuWidgets::ToggleSwitch(
            "No Interstitial & Banners",
            "Blokir iklan pop-up & banner di menu/run",
            &GameValues::feature_no_ads,
            MenuTheme::ColCoral(),
            s
        );
        MenuWidgets::ToggleSwitch(
            "Instant Rewarded Ads",
            "Klik tombol Ad langsung dapat hadiah tanpa tunggu",
            &GameValues::feature_free_rewarded_ads,
            MenuTheme::ColEmerald(),
            s
        );
    }
    MenuWidgets::EndCard();
}

inline void DrawTabPresets(float s) {
    if (MenuWidgets::BeginCard("##card_presets", s)) {
        MenuWidgets::DrawSectionHeader("QUICK PRESETS", MenuTheme::ColCyan(), s);
        float availW = ImGui::GetContentRegionAvail().x;
        float gap = 6.0f * s;
        float btnW = (availW - gap) * 0.5f;
        float btnH = 36.0f * s;

        if (MenuWidgets::ActionButton("God Runner", ImVec2(btnW, btnH), MenuTheme::ColEmerald(), s)) {
            GameValues::ApplyPresetGodRunner();
        }
        ImGui::SameLine(0.0f, gap);
        if (MenuWidgets::ActionButton("Coin Farmer", ImVec2(btnW, btnH), MenuTheme::ColGold(), s)) {
            GameValues::ApplyPresetCoinFarmer();
        }
        if (MenuWidgets::ActionButton("Max Chaos", ImVec2(btnW, btnH), MenuTheme::ColViolet(), s)) {
            GameValues::ApplyPresetMaxChaos();
        }
        ImGui::SameLine(0.0f, gap);
        if (MenuWidgets::ActionButton("Reset All", ImVec2(btnW, btnH), MenuTheme::ColCoral(), s)) {
            GameValues::ResetAll();
        }
    }
    MenuWidgets::EndCard();

    ImGui::Dummy(ImVec2(0.0f, 3.0f * s));

    if (MenuWidgets::BeginCard("##card_diag", s)) {
        MenuWidgets::DrawSectionHeader("RUNTIME DIAGNOSTICS", MenuTheme::ColGold(), s);
        ImGui::Text("Author       : Rizaru-Riralabs");
        ImGui::Text("Library      : librizarurira.so");
        ImGui::Text("libil2cpp.so : 0x%llX", static_cast<unsigned long long>(g_il2cppBaseMap.startAddress));
        ImGui::Text("Motor Hook   : %s", GameValues::motor_ready.load() ? "Captured" : "Waiting Run");
        ImGui::Text("Power Hook   : %s", GameValues::power_ready.load() ? "Captured" : "Waiting Run");
        ImGui::Text("Wallet Hook  : %s", GameValues::wallet_ready.load() ? "Captured" : "Waiting Menu");
        ImGui::Text("Active Mods  : %d enabled", GameValues::ActiveFeatureCount());
    }
    MenuWidgets::EndCard();
}

inline void DrawMenu() {
    EnsureResponsiveScale();
    float s = g_lastUiScale;
    DrawStaticWatermark(s);

    if (GameValues::toast_timer > 0.0f) {
        GameValues::toast_timer = (std::max)(0.0f, GameValues::toast_timer - ImGui::GetIO().DeltaTime);
    }

    if (!GameValues::show_menu) {
        DrawMinimizedPill(s);
        return;
    }

    ImGuiIO &io = ImGui::GetIO();
    float maxW = (std::max)(240.0f, io.DisplaySize.x * 0.90f);
    float maxH = (std::max)(260.0f, io.DisplaySize.y * 0.84f);
    float initW = (std::min)(365.0f * s, maxW);
    float initH = (std::min)(490.0f * s, maxH);

    ImGui::SetNextWindowPos(
        ImVec2((io.DisplaySize.x - initW) * 0.5f, (std::max)(24.0f * s, (io.DisplaySize.y - initH) * 0.28f)),
        ImGuiCond_FirstUseEver
    );
    ImGui::SetNextWindowSize(ImVec2(initW, initH), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSizeConstraints(ImVec2(240.0f * s, 260.0f * s), ImVec2(maxW, maxH));

    ImGuiWindowFlags winFlags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoScrollbar;
    if (ImGui::Begin("##SubwayModMenu", &GameValues::show_menu, winFlags)) {
        DrawHeader(s);

        static const char *const kTabLabels[] = {"Player", "Powers", "Economy", "Unlocks", "Presets"};
        MenuWidgets::DrawPillTabs(kTabLabels, 5, &GameValues::active_tab, s);
        ImGui::Dummy(ImVec2(0.0f, 3.0f * s));

        if (GameValues::toast_timer > 0.0f && GameValues::toast_message[0] != '\0') {
            ImDrawList *dl = ImGui::GetWindowDrawList();
            ImVec2 tp = ImGui::GetCursorScreenPos();
            float tw = ImGui::GetContentRegionAvail().x;
            float th = 24.0f * s;
            dl->AddRectFilled(tp, ImVec2(tp.x + tw, tp.y + th), MenuTheme::ColEmeraldSoft(), 7.0f * s);
            dl->AddRect(tp, ImVec2(tp.x + tw, tp.y + th), MenuTheme::ColEmerald(), 7.0f * s, 0, 1.0f * s);
            ImVec2 tSz = ImGui::CalcTextSize(GameValues::toast_message);
            dl->AddText(
                ImVec2(tp.x + (tw - tSz.x) * 0.5f, tp.y + (th - tSz.y) * 0.5f),
                MenuTheme::ColEmerald(),
                GameValues::toast_message
            );
            ImGui::Dummy(ImVec2(tw, th + 3.0f * s));
        }

        float footerH = 34.0f * s;
        float bodyH = (std::max)(80.0f * s, ImGui::GetContentRegionAvail().y - footerH - 4.0f * s);
        if (ImGui::BeginChild("##SubwayModBody", ImVec2(0.0f, bodyH), ImGuiChildFlags_None)) {
            switch (GameValues::active_tab) {
                case 0: DrawTabPlayer(s); break;
                case 1: DrawTabPowers(s); break;
                case 2: DrawTabEconomy(s); break;
                case 3: DrawTabUnlocks(s); break;
                default: DrawTabPresets(s); break;
            }
        }
        ImGui::EndChild();

        ImGui::Separator();
        float availW = ImGui::GetContentRegionAvail().x;
        float btnH = 27.0f * s;
        float btnW = (availW - 8.0f * s) * 0.5f;
        if (MenuWidgets::ActionButton("Reset Mods", ImVec2(btnW, btnH), MenuTheme::ColCoral(), s)) {
            GameValues::ResetAll();
        }
        ImGui::SameLine(0.0f, 8.0f * s);
        if (MenuWidgets::ActionButton("Minimize", ImVec2(btnW, btnH), MenuTheme::ColCyan(), s)) {
            GameValues::show_menu = false;
        }
    }
    ImGui::End();
}
