/*
 * Copyright (c) 2026 Rizaru-Riralabs (https://github.com/rizarudesu/LSPosed-ImGui-Kit)
 * SPDX-License-Identifier: MIT
 */

#pragma once

inline void InitPatches() {
    // Patch statis yang dijalankan satu kali saat library termuat.
    // Contoh:
    // PATCH("0x123456", "C0035FD6");
}

inline void Patches() {
    // Patch dinamis yang dikontrol oleh toggle di ImGui (dijalankan tiap frame).
    // Contoh:
    // PATCH_SWITCH("0x654321", "C0035FD6", GameValues::feature_no_ads);
}
