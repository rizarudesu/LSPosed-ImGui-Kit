/*
 * Copyright (c) 2026 Rizaru-Riralabs (https://github.com/rizarudesu/LSPosed-ImGui-Kit)
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <algorithm>
#include <atomic>
#include <cstdio>
#include <unordered_map>
#include <imgui.h>
#include "MenuTheme.h"

namespace MenuWidgets {

inline float &GetAnimState(ImGuiID id, float initial) {
    static std::unordered_map<ImGuiID, float> s_animMap;
    auto it = s_animMap.find(id);
    if (it == s_animMap.end()) {
        it = s_animMap.emplace(id, initial).first;
    }
    return it->second;
}

inline void DrawSectionHeader(const char *title, ImU32 accentCol, float s) {
    ImDrawList *dl = ImGui::GetWindowDrawList();
    ImVec2 pos = ImGui::GetCursorScreenPos();
    float barW = 3.5f * s;
    float textH = ImGui::GetTextLineHeight();

    dl->AddRectFilled(
        ImVec2(pos.x, pos.y + 1.5f * s),
        ImVec2(pos.x + barW, pos.y + textH - 1.5f * s),
        accentCol,
        barW * 0.5f
    );
    ImGui::SetCursorScreenPos(ImVec2(pos.x + barW + 7.0f * s, pos.y));
    ImGui::PushStyleColor(ImGuiCol_Text, MenuTheme::ToVec4(accentCol));
    ImGui::TextUnformatted(title);
    ImGui::PopStyleColor();
    ImGui::Dummy(ImVec2(0.0f, 2.0f * s));
}

inline bool BeginCard(const char *id, float s) {
    ImGui::PushStyleColor(ImGuiCol_ChildBg, MenuTheme::ToVec4(MenuTheme::ColCardBg()));
    ImGui::PushStyleColor(ImGuiCol_Border, MenuTheme::ToVec4(MenuTheme::ColBorder()));
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 11.0f * s);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(10.0f * s, 9.0f * s));
    bool open = ImGui::BeginChild(
        id,
        ImVec2(0.0f, 0.0f),
        ImGuiChildFlags_AutoResizeY | ImGuiChildFlags_Borders,
        ImGuiWindowFlags_NoScrollbar
    );
    return open;
}

inline void EndCard() {
    ImGui::EndChild();
    ImGui::PopStyleVar(2);
    ImGui::PopStyleColor(2);
}

inline bool ToggleSwitch(const char *label, const char *subtitle, bool *v, ImU32 accentCol, float s) {
    ImGui::PushID(label);
    ImDrawList *dl = ImGui::GetWindowDrawList();

    float availW = ImGui::GetContentRegionAvail().x;
    float lineH = ImGui::GetTextLineHeight();
    float rowH = (subtitle && subtitle[0] != '\0') ? (lineH * 1.95f + 10.0f * s) : (lineH + 14.0f * s);
    rowH = (std::max)(rowH, 34.0f * s);

    ImVec2 p = ImGui::GetCursorScreenPos();
    bool pressed = ImGui::InvisibleButton("##toggle_btn", ImVec2(availW, rowH));
    if (pressed) {
        *v = !(*v);
    }
    bool hovered = ImGui::IsItemHovered();

    ImGuiID animId = ImGui::GetID("##toggle_anim");
    float &t = GetAnimState(animId, *v ? 1.0f : 0.0f);
    float dt = std::clamp(ImGui::GetIO().DeltaTime, 0.001f, 0.1f);
    float target = *v ? 1.0f : 0.0f;
    t += (target - t) * std::clamp(dt * 14.0f, 0.0f, 1.0f);

    if (hovered || *v) {
        ImU32 rowBg = *v ? MenuTheme::LerpColor(IM_COL32(25, 33, 52, 160), (accentCol & 0x00FFFFFF) | 0x22000000, t)
                         : MenuTheme::ColRowHover();
        dl->AddRectFilled(p, ImVec2(p.x + availW, p.y + rowH), rowBg, 8.0f * s);
    }

    // Active dot indicator on left
    float dotR = 3.2f * s;
    ImU32 dotCol = MenuTheme::LerpColor(MenuTheme::ColTrackOff(), accentCol, t);
    dl->AddCircleFilled(ImVec2(p.x + 8.0f * s, p.y + rowH * 0.5f), dotR, dotCol);

    // Switch pill on right
    float switchW = 36.0f * s;
    float switchH = 20.0f * s;
    float switchX = p.x + availW - switchW - 6.0f * s;
    float switchY = p.y + (rowH - switchH) * 0.5f;

    ImU32 trackCol = MenuTheme::LerpColor(MenuTheme::ColTrackOff(), accentCol, t);
    dl->AddRectFilled(
        ImVec2(switchX, switchY),
        ImVec2(switchX + switchW, switchY + switchH),
        trackCol,
        switchH * 0.5f
    );

    float knobR = switchH * 0.37f;
    float knobMinX = switchX + switchH * 0.5f;
    float knobMaxX = switchX + switchW - switchH * 0.5f;
    float knobX = knobMinX + (knobMaxX - knobMinX) * t;
    float knobY = switchY + switchH * 0.5f;
    dl->AddCircleFilled(ImVec2(knobX, knobY), knobR, IM_COL32(255, 255, 255, 250));

    // Title & subtitle
    float textX = p.x + 18.0f * s;
    if (subtitle && subtitle[0] != '\0') {
        float topY = p.y + 5.0f * s;
        dl->AddText(ImVec2(textX, topY), MenuTheme::ColTextPrimary(), label);
        dl->AddText(
            ImGui::GetFont(),
            ImGui::GetFontSize() * 0.80f,
            ImVec2(textX, topY + lineH * 0.98f),
            MenuTheme::ColTextMuted(),
            subtitle
        );
    } else {
        float textY = p.y + (rowH - lineH) * 0.5f;
        dl->AddText(ImVec2(textX, textY), MenuTheme::ColTextPrimary(), label);
    }

    ImGui::PopID();
    return pressed;
}

inline bool ToggleSwitch(const char *label, const char *subtitle, std::atomic<bool> *v, ImU32 accentCol, float s) {
    bool val = v->load(std::memory_order_relaxed);
    bool pressed = ToggleSwitch(label, subtitle, &val, accentCol, s);
    if (pressed) {
        v->store(val, std::memory_order_relaxed);
    }
    return pressed;
}

inline bool StepperSliderFloat(
    const char *label,
    float *v,
    float vMin,
    float vMax,
    float step,
    const char *fmt,
    ImU32 accentCol,
    float s
) {
    bool changed = false;
    ImGui::PushID(label);

    float availW = ImGui::GetContentRegionAvail().x;
    char valBuf[32];
    std::snprintf(valBuf, sizeof(valBuf), fmt, *v);

    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 6.0f * s);
    ImGui::PushStyleColor(ImGuiCol_Text, MenuTheme::ToVec4(MenuTheme::ColTextMuted()));
    ImGui::TextUnformatted(label);
    ImGui::PopStyleColor();

    float valTextW = ImGui::CalcTextSize(valBuf).x;
    ImGui::SameLine(availW - valTextW - 6.0f * s);
    ImGui::PushStyleColor(ImGuiCol_Text, MenuTheme::ToVec4(accentCol));
    ImGui::TextUnformatted(valBuf);
    ImGui::PopStyleColor();

    float btnSize = 26.0f * s;
    float spacing = 6.0f * s;
    float sliderW = (std::max)(60.0f * s, availW - (btnSize * 2.0f + spacing * 2.0f + 10.0f * s));

    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 6.0f * s);
    if (ImGui::Button("-", ImVec2(btnSize, btnSize))) {
        *v = std::clamp(*v - step, vMin, vMax);
        changed = true;
    }
    ImGui::SameLine(0.0f, spacing);
    ImGui::SetNextItemWidth(sliderW);
    ImGui::PushStyleColor(ImGuiCol_SliderGrab, MenuTheme::ToVec4(accentCol));
    if (ImGui::SliderFloat("##slider", v, vMin, vMax, "")) {
        changed = true;
    }
    ImGui::PopStyleColor();
    ImGui::SameLine(0.0f, spacing);
    if (ImGui::Button("+", ImVec2(btnSize, btnSize))) {
        *v = std::clamp(*v + step, vMin, vMax);
        changed = true;
    }

    ImGui::PopID();
    return changed;
}

inline bool StepperSliderFloat(
    const char *label,
    std::atomic<float> *v,
    float vMin,
    float vMax,
    float step,
    const char *fmt,
    ImU32 accentCol,
    float s
) {
    float val = v->load(std::memory_order_relaxed);
    bool changed = StepperSliderFloat(label, &val, vMin, vMax, step, fmt, accentCol, s);
    if (changed) {
        v->store(val, std::memory_order_relaxed);
    }
    return changed;
}

inline bool StepperSliderInt(
    const char *label,
    int *v,
    int vMin,
    int vMax,
    int step,
    const char *fmt,
    ImU32 accentCol,
    float s
) {
    bool changed = false;
    ImGui::PushID(label);

    float availW = ImGui::GetContentRegionAvail().x;
    char valBuf[32];
    std::snprintf(valBuf, sizeof(valBuf), fmt, *v);

    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 6.0f * s);
    ImGui::PushStyleColor(ImGuiCol_Text, MenuTheme::ToVec4(MenuTheme::ColTextMuted()));
    ImGui::TextUnformatted(label);
    ImGui::PopStyleColor();

    float valTextW = ImGui::CalcTextSize(valBuf).x;
    ImGui::SameLine(availW - valTextW - 6.0f * s);
    ImGui::PushStyleColor(ImGuiCol_Text, MenuTheme::ToVec4(accentCol));
    ImGui::TextUnformatted(valBuf);
    ImGui::PopStyleColor();

    float btnSize = 26.0f * s;
    float spacing = 6.0f * s;
    float sliderW = (std::max)(60.0f * s, availW - (btnSize * 2.0f + spacing * 2.0f + 10.0f * s));

    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 6.0f * s);
    if (ImGui::Button("-", ImVec2(btnSize, btnSize))) {
        *v = std::clamp(*v - step, vMin, vMax);
        changed = true;
    }
    ImGui::SameLine(0.0f, spacing);
    ImGui::SetNextItemWidth(sliderW);
    ImGui::PushStyleColor(ImGuiCol_SliderGrab, MenuTheme::ToVec4(accentCol));
    if (ImGui::SliderInt("##slider", v, vMin, vMax, "")) {
        changed = true;
    }
    ImGui::PopStyleColor();
    ImGui::SameLine(0.0f, spacing);
    if (ImGui::Button("+", ImVec2(btnSize, btnSize))) {
        *v = std::clamp(*v + step, vMin, vMax);
        changed = true;
    }

    ImGui::PopID();
    return changed;
}

inline bool StepperSliderInt(
    const char *label,
    std::atomic<int> *v,
    int vMin,
    int vMax,
    int step,
    const char *fmt,
    ImU32 accentCol,
    float s
) {
    int val = v->load(std::memory_order_relaxed);
    bool changed = StepperSliderInt(label, &val, vMin, vMax, step, fmt, accentCol, s);
    if (changed) {
        v->store(val, std::memory_order_relaxed);
    }
    return changed;
}

inline bool ActionButton(const char *label, ImVec2 size, ImU32 accentCol, float s) {
    ImGui::PushID(label);
    ImDrawList *dl = ImGui::GetWindowDrawList();
    ImVec2 p = ImGui::GetCursorScreenPos();
    bool clicked = ImGui::InvisibleButton("##act_btn", size);
    bool hovered = ImGui::IsItemHovered();
    bool active = ImGui::IsItemActive();

    ImU32 bg = active
        ? ((accentCol & 0x00FFFFFF) | 0x66000000)
        : (hovered ? ((accentCol & 0x00FFFFFF) | 0x38000000) : ((accentCol & 0x00FFFFFF) | 0x20000000));
    ImU32 border = hovered || active ? accentCol : ((accentCol & 0x00FFFFFF) | 0x77000000);

    dl->AddRectFilled(p, ImVec2(p.x + size.x, p.y + size.y), bg, 9.0f * s);
    dl->AddRect(p, ImVec2(p.x + size.x, p.y + size.y), border, 9.0f * s, 0, 1.1f * s);

    ImVec2 textSz = ImGui::CalcTextSize(label);
    ImVec2 textPos(p.x + (size.x - textSz.x) * 0.5f, p.y + (size.y - textSz.y) * 0.5f);
    dl->AddText(textPos, MenuTheme::ColTextPrimary(), label);

    ImGui::PopID();
    return clicked;
}

inline void DrawPillTabs(const char *const *labels, int count, int *selected, float s) {
    ImDrawList *dl = ImGui::GetWindowDrawList();
    float availW = ImGui::GetContentRegionAvail().x;
    float gap = 5.0f * s;
    float tabW = (availW - gap * static_cast<float>(count - 1)) / static_cast<float>(count);
    float tabH = 29.0f * s;

    for (int i = 0; i < count; ++i) {
        if (i > 0) {
            ImGui::SameLine(0.0f, gap);
        }
        ImGui::PushID(i);
        ImVec2 p = ImGui::GetCursorScreenPos();
        if (ImGui::InvisibleButton("##tab", ImVec2(tabW, tabH))) {
            *selected = i;
        }
        bool isSel = (*selected == i);
        bool hovered = ImGui::IsItemHovered();

        ImU32 bg = isSel
            ? MenuTheme::ColCyanSoft()
            : (hovered ? MenuTheme::ColRowHover() : MenuTheme::ColCardBg());
        ImU32 border = isSel ? MenuTheme::ColCyan() : MenuTheme::ColBorder();
        ImU32 txtCol = isSel ? MenuTheme::ColCyan() : MenuTheme::ColTextMuted();

        dl->AddRectFilled(p, ImVec2(p.x + tabW, p.y + tabH), bg, 8.0f * s);
        dl->AddRect(p, ImVec2(p.x + tabW, p.y + tabH), border, 8.0f * s, 0, isSel ? 1.4f * s : 0.8f * s);

        ImVec2 txtSz = ImGui::CalcTextSize(labels[i]);
        dl->AddText(
            ImVec2(p.x + (tabW - txtSz.x) * 0.5f, p.y + (tabH - txtSz.y) * 0.5f),
            txtCol,
            labels[i]
        );
        ImGui::PopID();
    }
}

} // namespace MenuWidgets
