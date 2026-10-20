// widgets/selectable.cpp - ListView 条目实现
#include "im_fluent_internal.h"

namespace Fluent {
using namespace Detail;

static bool SelectableCore(const char* label, bool selected, const ImVec2& size_arg)
{
    const ImVec2 tsz = ImGui::CalcTextSize(label, nullptr, true);
    const float item_h = ImMax(Sc(34.0f), tsz.y + Sc(12.0f));
    ImVec2 sz(size_arg);
    if (sz.x <= 0.0f) sz.x = ImGui::GetContentRegionAvail().x;
    if (sz.y <= 0.0f) sz.y = item_h;
    sz.x = ImMax(sz.x, tsz.x + Sc(28.0f));

    ImGui::InvisibleButton(label, sz, ImGuiButtonFlags_EnableNav);
    const bool clicked = ImGui::IsItemClicked(ImGuiMouseButton_Left);
    const ImGuiID id = ImGui::GetID(label);
    const float ah = EaseAnim(Mix2(id, 1), (ImGui::IsItemHovered() && !ImGui::IsItemActive()) ? 1.0f : 0.0f);
    const float ap = EaseAnim(Mix2(id, 2), ImGui::IsItemActive() ? 1.0f : 0.0f);
    const float as = EaseAnim(Mix2(id, 3), selected ? 1.0f : 0.0f);

    const ImRect r(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
    const float rounding = Sc(g_metrics.CornerRadius);
    ImDrawList* dl = ImGui::GetWindowDrawList();

    // WinUI: 悬停 SubtleHover, 按压 SubtlePressed, 选中 SelectionFill + 描边
    const ImVec4 base = Mix(Mix(ImVec4(0, 0, 0, 0), g_palette.SubtleHover, ah), g_palette.SubtlePressed, ap);
    dl->AddRectFilled(r.Min, r.Max, U32(Mix(base, g_palette.SelectionFill, as)), rounding);
    if (as > 0.01f)
    {
        const ImVec2 o(0.5f, 0.5f);
        dl->AddRect(r.Min + o, r.Max - o, U32(WithAlpha(g_palette.ControlBorder, as)), rounding, 0, ImMax(1.0f, Sc(1.0f)));
        // 左侧强调条(选中指示器)
        const float bar_h = ImMax(Sc(12.0f), r.GetHeight() * 0.40f) * as;
        const float bar_w = ImMax(2.0f, Sc(3.0f));
        const float bx = r.Min.x + Sc(3.0f);
        const ImVec2 b0(bx, r.GetCenter().y - bar_h * 0.5f), b1(bx + bar_w, r.GetCenter().y + bar_h * 0.5f);
        dl->AddRectFilled(b0, b1, U32(WithAlpha(g_palette.Accent, as)), bar_w * 0.5f);
    }

    const ImVec2 tpos(r.Min.x + Sc(12.0f), r.GetCenter().y - tsz.y * 0.5f);
    ImGui::PushStyleColor(ImGuiCol_Text, Mix(g_palette.TextSecondary, g_palette.TextPrimary, ImMax(as, ah)));
    ImGui::RenderText(tpos, label, nullptr, true);
    ImGui::PopStyleColor();
    DrawFocusRing(r, rounding);
    return clicked;
}

bool Selectable(const char* label, bool selected, const ImVec2& size)
{
    return SelectableCore(label, selected, size);
}

bool Selectable(const char* label, bool* p_selected, const ImVec2& size)
{
    const bool clicked = SelectableCore(label, p_selected ? *p_selected : false, size);
    if (clicked && p_selected)
        *p_selected = !*p_selected;
    return clicked;
}

} // namespace Fluent
