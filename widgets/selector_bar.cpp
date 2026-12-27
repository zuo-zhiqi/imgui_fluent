// widgets/selector_bar.cpp - 分段选择器实现
#include "im_fluent_internal.h"

namespace Fluent {
using namespace Detail;

bool SelectorBar(const char* id, const char* const* items, int count, int* selected, bool stretch)
{
    if (items == nullptr || selected == nullptr || count <= 0)
        return false;
    *selected = ImClamp(*selected, 0, count - 1);
    if (id == nullptr) id = "##fluent_selector";

    ImGui::PushID(id);
    const ImGuiID base = ImGui::GetID("##selector");

    const float pad_x = Sc(16.0f);
    const float h = ImMax(Sc(g_metrics.ControlHeight), ImGui::GetTextLineHeight() + Sc(10.0f));
    float max_text_w = 0.0f;
    for (int i = 0; i < count; ++i)
        max_text_w = ImMax(max_text_w, ImGui::CalcTextSize(items[i] ? items[i] : "").x);
    const float avail_w = ImGui::GetContentRegionAvail().x;
    float seg_w = max_text_w + pad_x * 2.0f;
    if (stretch)
        seg_w = ImMax(seg_w, avail_w / (float)count);
    seg_w = ImMin(seg_w, ImMax(Sc(40.0f), avail_w / (float)count));
    const float total_w = seg_w * (float)count;

    const bool clicked = ImGui::InvisibleButton("##bar", ImVec2(total_w, h), ImGuiButtonFlags_EnableNav);
    const bool hovered = ImGui::IsItemHovered();
    const bool focused = ImGui::IsItemFocused();
    const ImGuiID iid = ImGui::GetID("##bar");

    bool changed = false;
    int hovered_idx = -1;
    if (hovered)
    {
        const float mx = ImGui::GetMousePos().x - ImGui::GetItemRectMin().x;
        hovered_idx = (int)(mx / seg_w);
        hovered_idx = ImClamp(hovered_idx, 0, count - 1);
    }
    if (clicked && hovered)
    {
        const int idx = ImClamp((int)((ImGui::GetMousePos().x - ImGui::GetItemRectMin().x) / seg_w), 0, count - 1);
        if (idx != *selected)
        {
            *selected = idx;
            changed = true;
        }
    }
    if (focused)
    {
        ImGui::SetKeyOwner(ImGuiKey_LeftArrow, iid);
        ImGui::SetKeyOwner(ImGuiKey_RightArrow, iid);
        if (ImGui::IsKeyPressed(ImGuiKey_LeftArrow, true) && *selected > 0)
        {
            (*selected)--;
            changed = true;
        }
        if (ImGui::IsKeyPressed(ImGuiKey_RightArrow, true) && *selected < count - 1)
        {
            (*selected)++;
            changed = true;
        }
    }

    const ImRect r(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
    const float rounding = Sc(g_metrics.CornerRadius + 1.0f);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    dl->AddRectFilled(r.Min, r.Max, U32(g_palette.ControlFill), rounding);
    dl->AddRect(r.Min + ImVec2(0.5f, 0.5f), r.Max - ImVec2(0.5f, 0.5f), U32(g_palette.ControlBorder), rounding, 0, ImMax(1.0f, Sc(1.0f)));

    if (hovered_idx >= 0 && hovered_idx != *selected)
    {
        const float x0 = r.Min.x + seg_w * (float)hovered_idx + Sc(2.0f);
        dl->AddRectFilled(ImVec2(x0, r.Min.y + Sc(2.0f)), ImVec2(x0 + seg_w - Sc(4.0f), r.Max.y - Sc(2.0f)),
                          U32(g_palette.SubtleHover), ImMax(0.0f, rounding - Sc(2.0f)));
    }

    const float at = EaseAnim(Mix2(iid, 1), (float)*selected);
    const float ix0 = r.Min.x + seg_w * at + Sc(2.0f);
    const float ir = ImMax(0.0f, rounding - Sc(2.0f));
    dl->AddRectFilled(ImVec2(ix0, r.Min.y + Sc(2.0f)), ImVec2(ix0 + seg_w - Sc(4.0f), r.Max.y - Sc(2.0f)),
                      U32(Mix(g_palette.Surface, g_palette.CardBackground, 0.35f)), ir);
    dl->AddRect(ImVec2(ix0 + 0.5f, r.Min.y + Sc(2.5f)), ImVec2(ix0 + seg_w - Sc(4.5f), r.Max.y - Sc(2.5f)),
                U32(g_palette.ControlBorder), ir, 0, ImMax(1.0f, Sc(1.0f)));

    const float line_h = ImGui::GetTextLineHeight();
    for (int i = 0; i < count; ++i)
    {
        const char* label = items[i] ? items[i] : "";
        const float tsz = ImGui::CalcTextSize(label).x;
        const float cx = r.Min.x + seg_w * ((float)i + 0.5f);
        const ImVec4 col = (i == *selected) ? g_palette.TextPrimary : g_palette.TextSecondary;
        if (i == *selected)
            PushText(TextVariant::BodyStrong);
        dl->PushClipRect(ImVec2(r.Min.x + seg_w * (float)i, r.Min.y),
                         ImVec2(r.Min.x + seg_w * (float)(i + 1), r.Max.y), true);
        dl->AddText(ImVec2(cx - tsz * 0.5f, r.GetCenter().y - line_h * 0.5f), U32(col), label);
        dl->PopClipRect();
        if (i == *selected)
            PopText();
    }
    if (focused)
        DrawFocusRingAt(r, rounding);
    ImGui::PopID();
    return changed;
}

} // namespace Fluent
