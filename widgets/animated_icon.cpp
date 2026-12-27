// widgets/animated_icon.cpp - 图标状态切换动画实现
#include "im_fluent_internal.h"

namespace Fluent {
using namespace Detail;

void AnimatedIcon(const char* id, ImWchar glyph_off, ImWchar glyph_on, bool state, float size)
{
    if (id == nullptr) id = "##fluent_animicon";
    const float s = Sc(size);
    ImGui::PushID(id);
    const ImGuiID base = ImGui::GetID("##anim");
    const float a = EaseAnim(Mix2(base, 1), state ? 1.0f : 0.0f, 18.0f);
    ImGui::Dummy(ImVec2(s, s));
    const ImRect r(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
    const float font_size = ImGui::GetStyle().FontSizeBase * (g_metrics.IconSize / 16.0f) * (size / 24.0f);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImVec4 col = g_palette.TextPrimary;

    if (glyph_off != 0 && a < 0.995f)
    {
        const float alpha = 1.0f - a;
        const float dy = -a * s * 0.55f;
        dl->PushClipRect(r.Min, r.Max, true);
        DrawIconGlyph(ImRect(ImVec2(r.Min.x, r.Min.y + dy), ImVec2(r.Max.x, r.Max.y + dy)),
                      glyph_off, U32(WithAlpha(col, alpha)), font_size);
        dl->PopClipRect();
    }
    if (glyph_on != 0 && a > 0.005f)
    {
        const float alpha = a;
        const float dy = (1.0f - a) * s * 0.55f;
        dl->PushClipRect(r.Min, r.Max, true);
        DrawIconGlyph(ImRect(ImVec2(r.Min.x, r.Min.y + dy), ImVec2(r.Max.x, r.Max.y + dy)),
                      glyph_on, U32(WithAlpha(col, alpha)), font_size);
        dl->PopClipRect();
    }
    ImGui::PopID();
}

} // namespace Fluent
