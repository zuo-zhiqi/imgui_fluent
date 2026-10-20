// widgets/toggle_switch.cpp - WinUI ToggleSwitch 实现
#include "im_fluent_internal.h"

namespace Fluent {
using namespace Detail;

bool ToggleSwitch(const char* label, bool* value, const char* on_text, const char* off_text)
{
    PreLabel(label);

    const char* id_src = (label && label[0]) ? label : "##fluent_switch";
    const char* content = *value ? on_text : off_text;
    const ImVec2 tsz = (content && content[0]) ? ImGui::CalcTextSize(content, nullptr, true) : ImVec2(0.0f, 0.0f);
    const float w_track = Sc(g_metrics.SwitchW), h_track = Sc(g_metrics.SwitchH);
    const float gap = tsz.x > 0.0f ? Sc(12.0f) : 0.0f;
    const ImVec2 size(w_track + gap + tsz.x, ImMax(Sc(28.0f), h_track + Sc(8.0f)));

    ImGui::InvisibleButton(id_src, size, ImGuiButtonFlags_EnableNav);
    bool changed = false;
    if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) { *value = !*value; changed = true; }

    const ImGuiID id = ImGui::GetID(id_src);
    const float ah = EaseAnim(Mix2(id, 1), (ImGui::IsItemHovered() && !ImGui::IsItemActive()) ? 1.0f : 0.0f);
    const float ap = EaseAnim(Mix2(id, 2), ImGui::IsItemActive() ? 1.0f : 0.0f);
    const float ac = EaseAnim(Mix2(id, 4), *value ? 1.0f : 0.0f);

    const ImVec2 p = ImGui::GetItemRectMin();
    ImRect track(p.x, p.y + (size.y - h_track) * 0.5f, p.x + w_track, p.y + (size.y - h_track) * 0.5f + h_track);
    ImDrawList* dl = ImGui::GetWindowDrawList();

    const ImVec4 off_fill = Mix(Mix(g_palette.ControlFill, g_palette.ControlFillHover, ah), g_palette.ControlFillPressed, ap);
    const ImVec4 on_fill = Mix(Mix(g_palette.Accent, g_palette.AccentHover, ah), g_palette.AccentPressed, ap);
    dl->AddRectFilled(track.Min, track.Max, U32(Mix(off_fill, on_fill, ac)), h_track * 0.5f);
    const ImVec4 bd = WithAlpha(Mix(g_palette.TextSecondary, g_palette.TextPrimary, ah), 1.0f - ac);
    const float t = ImMax(1.0f, Sc(1.0f));
    if (bd.w > 0.01f)
        dl->AddRect(track.Min + ImVec2(t * 0.5f, t * 0.5f), track.Max - ImVec2(t * 0.5f, t * 0.5f), U32(bd), h_track * 0.5f, 0, t);

    // 滑钮: 直径 12 -> 16，沿轨道中心线滑动
    const ImVec2 knob_c(ImLerp(track.Min.x + h_track * 0.5f, track.Max.x - h_track * 0.5f, ac), track.GetCenter().y);
    const float knob_r = ImLerp(h_track * 0.30f, h_track * 0.40f, ac);
    dl->AddCircleFilled(knob_c, knob_r, U32(Mix(g_palette.TextPrimary, g_palette.TextOnAccent, ac)));

    ImGui::PushStyleColor(ImGuiCol_Text, Mix(g_palette.TextSecondary, g_palette.TextPrimary, ac));
    ImGui::RenderText(ImVec2(track.Max.x + gap, p.y + (size.y - tsz.y) * 0.5f), content);
    ImGui::PopStyleColor();
    DrawFocusRing(ImRect(p, p + size), h_track * 0.5f);
    return changed;
}

} // namespace Fluent
