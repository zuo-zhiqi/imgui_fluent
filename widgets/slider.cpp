// widgets/slider.cpp - WinUI Slider 实现
#include "im_fluent_internal.h"

namespace Fluent {
using namespace Detail;

static bool SliderCore(const char* label, float* v, float v_min, float v_max, const char* value_text)
{
    const char* id_src = label ? label : "##fluent_slider";
    const float w = ImMax(ImGui::CalcItemWidth(), Sc(120.0f));

    // 头部: 左标签 + 右数值, 独占一行(先取游标位置再占位, 否则会与下方轨道重叠)
    const ImVec2 hp = ImGui::GetCursorScreenPos();
    ImGui::Dummy(ImVec2(w, ImGui::GetTextLineHeight()));
    if (label && label[0])
    {
        ImGui::PushStyleColor(ImGuiCol_Text, g_palette.TextPrimary);
        ImGui::RenderText(hp, label, nullptr, true);
        ImGui::PopStyleColor();
    }
    {
        const ImVec2 vsz = ImGui::CalcTextSize(value_text, nullptr, true);
        ImGui::PushStyleColor(ImGuiCol_Text, g_palette.TextSecondary);
        ImGui::RenderText(ImVec2(hp.x + w - vsz.x, hp.y), value_text, nullptr, true);
        ImGui::PopStyleColor();
    }

    const float thumb_r = Sc(g_metrics.SliderThumbRadius);
    const float row_h = ImMax(Sc(28.0f), thumb_r * 2.0f + Sc(4.0f));
    ImGui::InvisibleButton(id_src, ImVec2(w, row_h), ImGuiButtonFlags_EnableNav);
    bool changed = false;
    const ImGuiID id = ImGui::GetID(id_src);
    const bool hovered = ImGui::IsItemHovered();
    const bool held = ImGui::IsItemActive();

    const ImVec2 p = ImGui::GetItemRectMin();
    const ImVec2 m(p.x + w, p.y + row_h);
    const float x0 = p.x + thumb_r, x1 = m.x - thumb_r;
    const float cy = p.y + row_h * 0.5f;

    if (held && ImGui::IsMouseDown(ImGuiMouseButton_Left) && x1 > x0)
    {
        const float tg = ImClamp((ImGui::GetMousePos().x - x0) / (x1 - x0), 0.0f, 1.0f);
        const float nv = ImClamp(v_min + tg * (v_max - v_min), v_min, v_max);
        if (nv != *v) { *v = nv; changed = true; }
    }

    const float span = (v_max - v_min != 0.0f) ? (v_max - v_min) : 1.0f;
    const float tg = ImClamp((*v - v_min) / span, 0.0f, 1.0f);
    const float cx = ImLerp(x0, x1, tg);
    const float ah = EaseAnim(Mix2(id, 1), hovered ? 1.0f : 0.0f);
    const float ap = EaseAnim(Mix2(id, 2), held ? 1.0f : 0.0f);
    ImDrawList* dl = ImGui::GetWindowDrawList();

    const float th = ImMax(2.0f, Sc(g_metrics.SliderTrackHeight));
    dl->AddRectFilled(ImVec2(x0 - th, cy - th * 0.5f), ImVec2(x1 + th, cy + th * 0.5f), U32(g_palette.SliderTrack), th * 0.5f);
    dl->AddRectFilled(ImVec2(x0 - th, cy - th * 0.5f), ImVec2(cx, cy + th * 0.5f), U32(g_palette.TextPrimary), th * 0.5f);

    const float r = thumb_r * ImLerp(1.0f, 0.92f, ap);
    const float ring_t = ImMax(2.0f, Sc(3.5f));
    const ImVec4 ring_col = Mix(Mix(g_palette.Accent, g_palette.AccentHover, ah), g_palette.AccentPressed, ap);
    dl->AddCircleFilled(ImVec2(cx, cy), r - ring_t * 0.5f, U32(g_palette.TextOnAccent));
    dl->AddCircle(ImVec2(cx, cy), r - ring_t * 0.5f, U32(ring_col), 0, ring_t);

    DrawFocusRing(ImRect(p, m), r);
    return changed;
}

bool SliderFloat(const char* label, float* v, float v_min, float v_max, const char* fmt)
{
    char buf[64];
    ImFormatString(buf, IM_COUNTOF(buf), fmt, *v);
    return SliderCore(label, v, v_min, v_max, buf);
}

bool SliderInt(const char* label, int* v, int v_min, int v_max, const char* fmt)
{
    float fv = (float)*v;
    char buf[64];
    ImFormatString(buf, IM_COUNTOF(buf), fmt, *v);
    SliderCore(label, &fv, (float)v_min, (float)v_max, buf);
    const int iv = ImClamp((int)(fv + (fv >= 0.0f ? 0.5f : -0.5f)), v_min, v_max);
    if (iv != *v) { *v = iv; return true; }
    return false;
}

} // namespace Fluent
