// widgets/progress.cpp - ProgressBar / ProgressRing 实现
#include "im_fluent_internal.h"

namespace Fluent {
using namespace Detail;

void ProgressBar(float fraction, const ImVec2& size_arg, const char* label)
{
    ImVec2 size = ImGui::CalcItemSize(size_arg, 100.0f, 0.0f);
    size.y = ImMax(Sc(g_metrics.ProgressHeight), size.y);
    ImGui::Dummy(size);

    const ImVec2 p = ImGui::GetItemRectMin(), m = ImGui::GetItemRectMax();
    const float h = m.y - p.y, r = h * 0.5f;
    const float f = ImClamp(fraction, 0.0f, 1.0f);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    dl->AddRectFilled(p, m, U32(g_palette.SliderTrack), r);
    const float min_w = ImMax(h * 2.0f, Sc(16.0f)); // WinUI 指示条最短长度
    if (f > 0.0f)
        dl->AddRectFilled(p, ImVec2(p.x + ImMax(f * (m.x - p.x), min_w), m.y), U32(g_palette.Accent), r);
    if (label && ImGui::IsItemHovered())
        ImGui::SetTooltip("%s", label);
}

void ProgressRing(float size_px)
{
    const float s = Sc(size_px);
    ImGui::Dummy(ImVec2(s, s));
    const ImVec2 p = ImGui::GetItemRectMin(), m = ImGui::GetItemRectMax();
    const ImVec2 c((p.x + m.x) * 0.5f, (p.y + m.y) * 0.5f);
    const float thick = ImMax(2.0f, s * 0.10f);
    const float r = s * 0.5f - thick;
    const float t = (float)ImGui::GetTime();
    const float a0 = t * 4.6f;                                   // 整体旋转
    const float sweep = IM_PI * (1.05f + 0.55f * sinf(t * 2.4f)); // 尾迹伸缩
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImU32 col = U32(g_palette.Accent);

    dl->PathArcTo(c, r, a0, a0 + sweep, 48);
    dl->PathStroke(col, thick);
    dl->AddCircleFilled(ImVec2(c.x + cosf(a0) * r, c.y + sinf(a0) * r), thick * 0.5f, col);           // 圆头端点
    dl->AddCircleFilled(ImVec2(c.x + cosf(a0 + sweep) * r, c.y + sinf(a0 + sweep) * r), thick * 0.5f, col);
}

} // namespace Fluent
