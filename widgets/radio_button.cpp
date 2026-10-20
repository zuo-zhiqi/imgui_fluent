// widgets/radio_button.cpp - WinUI RadioButton 实现
#include "im_fluent_internal.h"

namespace Fluent {
using namespace Detail;

bool RadioButton(const char* label, bool active)
{
    const float box = Sc(g_metrics.CheckSize);
    const ImVec2 tsz = ImGui::CalcTextSize(label, nullptr, true);
    const float gap = tsz.x > 0.0f ? Sc(8.0f) : 0.0f;
    const ImVec2 size(box + gap + tsz.x, ImMax(Sc(g_metrics.ControlHeight), box));

    ImGui::InvisibleButton(label, size, ImGuiButtonFlags_EnableNav);
    const bool pressed = ImGui::IsItemClicked(ImGuiMouseButton_Left);

    const ImGuiID id = ImGui::GetID(label);
    const float ah = EaseAnim(Mix2(id, 1), ImGui::IsItemHovered() ? 1.0f : 0.0f);
    const float ac = EaseAnim(Mix2(id, 2), active ? 1.0f : 0.0f);
    const float ap = EaseAnim(Mix2(id, 3), ImGui::IsItemActive() ? 1.0f : 0.0f);

    const ImVec2 p = ImGui::GetItemRectMin();
    const ImVec2 c(p.x + box * 0.5f, p.y + size.y * 0.5f);
    const float r_out = box * 0.5f;
    ImDrawList* dl = ImGui::GetWindowDrawList();

    const float t = ImMax(1.0f, Sc(1.5f));
    const ImVec4 accent = Mix(g_palette.Accent, g_palette.AccentPressed, ap);
    const ImVec4 pad = Mix(g_palette.ControlFillHover, g_palette.ControlFillPressed, ap);
    const ImVec4 bd = Mix(Mix(g_palette.TextSecondary, g_palette.TextPrimary, ah), accent, ac);
    // 悬停/按压时圆内垫一层底色, 按压比悬停更暗
    dl->AddCircleFilled(c, r_out - t, U32(WithAlpha(pad, pad.w * ah * (1.0f - ac))), 0);
    dl->AddCircle(c, r_out - t * 0.5f, U32(bd), 0, t);
    if (ac > 0.02f)
        dl->AddCircleFilled(c, box * 0.24f * ac, U32(WithAlpha(accent, ac)));

    if (tsz.x > 0.0f)
    {
        ImGui::PushStyleColor(ImGuiCol_Text, g_palette.TextPrimary);
        ImGui::RenderText(ImVec2(c.x + r_out + gap, p.y + (size.y - tsz.y) * 0.5f), label, nullptr, true);
        ImGui::PopStyleColor();
    }
    DrawFocusRing(ImRect(p, p + size), r_out);
    return pressed;
}

bool RadioButton(const char* label, bool* value, bool v_button)
{
    const bool pressed = RadioButton(label, *value == v_button);
    if (pressed && *value != v_button) { *value = v_button; return true; }
    return false;
}

bool RadioButton(const char* label, int* value, int v_button)
{
    const bool pressed = RadioButton(label, *value == v_button);
    if (pressed && *value != v_button) { *value = v_button; return true; }
    return false;
}

} // namespace Fluent
