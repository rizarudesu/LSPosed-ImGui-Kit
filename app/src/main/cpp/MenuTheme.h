/*
 * Copyright (c) 2026 Rizaru-Riralabs (https://github.com/rizarudesu/LSPosed-ImGui-Kit)
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <algorithm>
#include <imgui.h>

namespace MenuTheme {

// Skala responsif berbasis DP (~410dp lebar referensi portrait)
inline float GetUiScale(float width, float height) {
    float minDim = (std::min)(width, height);
    if (minDim <= 0.0f) {
        return 2.4f;
    }
    return std::clamp(minDim / 415.0f, 1.55f, 3.6f);
}

inline ImU32 ColWindowBg()      { return IM_COL32(13, 16, 26, 242); }
inline ImU32 ColHeaderBg()      { return IM_COL32(18, 23, 37, 255); }
inline ImU32 ColCardBg()        { return IM_COL32(22, 28, 44, 245); }
inline ImU32 ColRowHover()      { return IM_COL32(31, 39, 60, 255); }
inline ImU32 ColBorder()        { return IM_COL32(48, 60, 90, 185); }
inline ImU32 ColTrackOff()      { return IM_COL32(50, 60, 84, 255); }
inline ImU32 ColCyan()          { return IM_COL32(0, 224, 255, 255); }
inline ImU32 ColCyanSoft()      { return IM_COL32(0, 224, 255, 38); }
inline ImU32 ColEmerald()       { return IM_COL32(46, 229, 157, 255); }
inline ImU32 ColEmeraldSoft()   { return IM_COL32(46, 229, 157, 40); }
inline ImU32 ColGold()          { return IM_COL32(255, 184, 77, 255); }
inline ImU32 ColGoldSoft()      { return IM_COL32(255, 184, 77, 38); }
inline ImU32 ColCoral()         { return IM_COL32(255, 84, 112, 255); }
inline ImU32 ColCoralSoft()     { return IM_COL32(255, 84, 112, 38); }
inline ImU32 ColViolet()        { return IM_COL32(167, 139, 250, 255); }
inline ImU32 ColVioletSoft()    { return IM_COL32(167, 139, 250, 38); }
inline ImU32 ColTextPrimary()   { return IM_COL32(240, 244, 252, 255); }
inline ImU32 ColTextMuted()     { return IM_COL32(146, 161, 188, 255); }

inline ImVec4 ToVec4(ImU32 col) {
    return ImGui::ColorConvertU32ToFloat4(col);
}

inline ImU32 LerpColor(ImU32 a, ImU32 b, float t) {
    t = std::clamp(t, 0.0f, 1.0f);
    ImVec4 va = ImGui::ColorConvertU32ToFloat4(a);
    ImVec4 vb = ImGui::ColorConvertU32ToFloat4(b);
    return ImGui::ColorConvertFloat4ToU32(ImVec4(
        va.x + (vb.x - va.x) * t,
        va.y + (vb.y - va.y) * t,
        va.z + (vb.z - va.z) * t,
        va.w + (vb.w - va.w) * t
    ));
}

inline void ApplyStyle(float uiScale) {
    ImGuiIO &io = ImGui::GetIO();
    io.FontGlobalScale = uiScale * 0.88f;

    ImGuiStyle &style = ImGui::GetStyle();
    style = ImGuiStyle();
    ImGui::StyleColorsDark(&style);

    style.WindowRounding = 14.0f * uiScale;
    style.ChildRounding = 11.0f * uiScale;
    style.FrameRounding = 8.0f * uiScale;
    style.GrabRounding = 8.0f * uiScale;
    style.PopupRounding = 10.0f * uiScale;
    style.ScrollbarRounding = 8.0f * uiScale;

    style.WindowBorderSize = 1.2f * uiScale;
    style.ChildBorderSize = 1.0f * uiScale;
    style.FrameBorderSize = 0.0f;

    style.WindowPadding = ImVec2(12.0f * uiScale, 10.0f * uiScale);
    style.FramePadding = ImVec2(10.0f * uiScale, 7.0f * uiScale);
    style.ItemSpacing = ImVec2(8.0f * uiScale, 7.0f * uiScale);
    style.ItemInnerSpacing = ImVec2(6.0f * uiScale, 5.0f * uiScale);
    style.ScrollbarSize = 8.0f * uiScale;
    style.GrabMinSize = 16.0f * uiScale;
    style.TouchExtraPadding = ImVec2(4.0f * uiScale, 4.0f * uiScale);

    ImVec4 *c = style.Colors;
    c[ImGuiCol_WindowBg]         = ToVec4(ColWindowBg());
    c[ImGuiCol_ChildBg]          = ImVec4(0, 0, 0, 0);
    c[ImGuiCol_Border]           = ToVec4(ColBorder());
    c[ImGuiCol_Text]             = ToVec4(ColTextPrimary());
    c[ImGuiCol_TextDisabled]     = ToVec4(ColTextMuted());
    c[ImGuiCol_FrameBg]          = ImVec4(0.11f, 0.14f, 0.22f, 1.0f);
    c[ImGuiCol_FrameBgHovered]   = ImVec4(0.15f, 0.19f, 0.29f, 1.0f);
    c[ImGuiCol_FrameBgActive]    = ImVec4(0.18f, 0.23f, 0.35f, 1.0f);
    c[ImGuiCol_Button]           = ImVec4(0.12f, 0.16f, 0.25f, 1.0f);
    c[ImGuiCol_ButtonHovered]    = ImVec4(0.17f, 0.22f, 0.34f, 1.0f);
    c[ImGuiCol_ButtonActive]     = ImVec4(0.00f, 0.65f, 0.80f, 0.90f);
    c[ImGuiCol_SliderGrab]       = ToVec4(ColCyan());
    c[ImGuiCol_SliderGrabActive] = ToVec4(ColEmerald());
    c[ImGuiCol_ScrollbarBg]      = ImVec4(0.06f, 0.08f, 0.13f, 0.45f);
    c[ImGuiCol_ScrollbarGrab]    = ImVec4(0.24f, 0.31f, 0.46f, 0.85f);
    c[ImGuiCol_ScrollbarGrabHovered] = ToVec4(ColCyan());
    c[ImGuiCol_Separator]        = ToVec4(ColBorder());
}

} // namespace MenuTheme
