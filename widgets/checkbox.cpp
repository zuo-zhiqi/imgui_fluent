// widgets/checkbox.cpp - WinUI CheckBox 实现
#include "im_fluent_internal.h"

namespace Fluent {
using namespace Detail;

bool CheckBox(const char* label, bool* value)
{
    const float box = Sc(g_metrics.CheckSize);
    const ImVec2 tsz = ImGui::CalcTextSize(label, nullptr, true);
    const float gap = tsz.x > 0.0f ? Sc(8.0f) : 0.0f;
    const ImVec2 size(box + gap + tsz.x, ImMax(Sc(g_metrics.ControlHeight), box));

    ImGui::InvisibleButton(label, size, ImGuiButtonFlags_EnableNav);
    bool changed = false;
    if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) { *value = !*value; changed = true; }

    const ImGuiID id = ImGui::GetID(label);
    const float ah = EaseAnim(Mix2(id, 1), ImGui::IsItemHovered() ? 1.0f : 0.0f);
    const float ac = EaseAnim(Mix2(id, 2), *value ? 1.0f : 0.0f);
    const float ap = EaseAnim(Mix2(id, 3), ImGui::IsItemActive() ? 1.0f : 0.0f);

    const ImVec2 p = ImGui::GetItemRectMin();
    ImRect b(p.x, p.y + (size.y - box) * 0.5f, p.x + box, p.y + (size.y - box) * 0.5f + box);
    const float rounding = ImMax(1.0f, box * 0.15f);
    ImDrawList* dl = ImGui::GetWindowDrawList();

    // 悬停时未选中框垫一层 ControlFill, 按压再压暗一档; 选中后整框变强调色
    const ImVec4 pad = Mix(g_palette.ControlFillHover, g_palette.ControlFillPressed, ap);
    const ImVec4 accent = Mix(g_palette.Accent, g_palette.AccentPressed, ap);
    dl->AddRectFilled(b.Min, b.Max, U32(WithAlpha(pad, pad.w * ah * (1.0f - ac))), rounding);
    dl->AddRectFilled(b.Min, b.Max, U32(WithAlpha(accent, ac)), rounding);
    const ImVec4 bd = Mix(Mix(g_palette.TextSecondary, g_palette.TextPrimary, ah), accent, ac);
    const float t = ImMax(1.0f, Sc(1.5f));
    dl->AddRect(b.Min + ImVec2(t * 0.5f, t * 0.5f), b.Max - ImVec2(t * 0.5f, t * 0.5f), U32(bd), rounding, 0, t);

    if (ac > 0.02f) // 对勾
    {
        const ImVec2 c = b.GetCenter();
        const ImVec2 pts[3] = {
            ImVec2(c.x - box * 0.24f, c.y + box * 0.02f),
            ImVec2(c.x - box * 0.06f, c.y + box * 0.20f),
            ImVec2(c.x + box * 0.26f, c.y - box * 0.18f),
        };
        dl->AddPolyline(pts, 3, U32(WithAlpha(g_palette.TextOnAccent, ac)), ImMax(1.0f, box * 0.10f));
    }

    if (tsz.x > 0.0f)
    {
        ImGui::PushStyleColor(ImGuiCol_Text, g_palette.TextPrimary);
        ImGui::RenderText(ImVec2(b.Max.x + gap, p.y + (size.y - tsz.y) * 0.5f), label, nullptr, true);
        ImGui::PopStyleColor();
    }
    DrawFocusRing(ImRect(p, p + size), rounding);
    return changed;
}

} // namespace Fluent
