// widgets/skeleton.cpp - 骨架屏实现
#include "im_fluent_internal.h"

namespace Fluent {
using namespace Detail;

void Skeleton(float width, float height, float rounding)
{
    const float w = width > 0.0f ? width : ImGui::GetContentRegionAvail().x;
    const float h = height > 0.0f ? height : ImGui::GetTextLineHeight();
    ImGui::Dummy(ImVec2(w, h));
    const ImRect r(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
    const float rad = Sc(rounding);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    dl->AddRectFilled(r.Min, r.Max, U32(g_palette.ControlFill), rad);

    // 高光带: 沿主轴循环移动, 只在圆角内部绘制避免四个角露出
    const float t = fmodf((float)ImGui::GetTime() * 0.55f, 1.0f);
    const float band_w = ImMax(Sc(24.0f), w * 0.35f);
    const float travel = w + band_w * 2.0f;
    const float cx = r.Min.x - band_w + travel * t;
    const float inset = rad;
    const ImVec4 hi = Mix(g_palette.ControlFill, g_palette.TextPrimary, 0.10f);
    dl->PushClipRect(ImVec2(r.Min.x + inset, r.Min.y), ImVec2(r.Max.x - inset, r.Max.y), true);
    const ImU32 left_col = U32(WithAlpha(hi, 0.0f));
    const ImU32 mid_col = U32(hi);
    dl->AddRectFilledMultiColor(ImVec2(cx, r.Min.y), ImVec2(cx + band_w, r.Max.y), left_col, mid_col, mid_col, left_col);
    dl->PopClipRect();
}

void SkeletonText(int lines, float line_height, float line_spacing)
{
    lines = ImClamp(lines, 1, 16);
    const float h = line_height > 0.0f ? line_height : ImGui::GetTextLineHeight();
    const float spacing = line_spacing >= 0.0f ? line_spacing : Sc(6.0f);
    const float full = ImGui::GetContentRegionAvail().x;
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0.0f, spacing));
    for (int i = 0; i < lines; ++i)
        Skeleton(i == lines - 1 && lines > 1 ? full * 0.7f : full, h, 4.0f);
    ImGui::PopStyleVar();
}

} // namespace Fluent
