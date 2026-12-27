// widgets/rating_control.cpp - 星级评分实现
#include "im_fluent_internal.h"

namespace Fluent {
using namespace Detail;

namespace {

void StarPoints(ImVec2 center, float r, ImVec2 out[10])
{
    const float inner = r * 0.42f;
    for (int i = 0; i < 10; ++i)
    {
        const float a = -IM_PI * 0.5f + (float)i * IM_PI / 5.0f;
        const float rad = (i & 1) ? inner : r;
        out[i] = ImVec2(center.x + cosf(a) * rad, center.y + sinf(a) * rad);
    }
}

void FillStar(ImDrawList* dl, ImVec2 center, float r, ImU32 col)
{
    ImVec2 pts[10];
    StarPoints(center, r, pts);
    for (int i = 0; i < 10; ++i)
        dl->AddTriangleFilled(center, pts[i], pts[(i + 1) % 10], col);
}

void OutlineStar(ImDrawList* dl, ImVec2 center, float r, ImU32 col, float thickness)
{
    ImVec2 pts[10];
    StarPoints(center, r, pts);
    dl->AddPolyline(pts, 10, col, ImDrawFlags_Closed, thickness);
}

bool RatingCore(const char* id, float* value, int max_stars, bool allow_half, bool readonly)
{
    if (value == nullptr)
        return false;
    max_stars = ImClamp(max_stars, 1, 10);
    *value = ImClamp(*value, 0.0f, (float)max_stars);

    ImGui::PushID(id);
    const ImGuiID base = ImGui::GetID("##rating");
    const float star_sz = Sc(20.0f);
    const float gap = Sc(3.0f);
    const float cell = star_sz + gap;
    const float total_w = cell * (float)max_stars - gap;
    const float h = ImMax(star_sz + Sc(6.0f), Sc(24.0f));
    const bool clicked = ImGui::InvisibleButton("##hit", ImVec2(total_w, h), ImGuiButtonFlags_EnableNav);
    const bool hovered = ImGui::IsItemHovered();
    const bool focused = ImGui::IsItemFocused();
    const ImRect r(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());

    const float step = allow_half ? 0.5f : 1.0f;
    float preview = -1.0f;
    if (hovered && !readonly)
    {
        const float mx = ImGui::GetMousePos().x - r.Min.x;
        int idx = (int)(mx / cell);
        idx = ImClamp(idx, 0, max_stars - 1);
        const float frac = (mx - cell * (float)idx) / cell;
        preview = (float)idx + (allow_half && frac < 0.5f ? 0.5f : 1.0f);
    }

    bool changed = false;
    if (clicked && !readonly && preview > 0.0f)
    {
        const float nv = (preview == *value) ? 0.0f : preview; // 再点同值清零
        if (nv != *value)
        {
            *value = nv;
            changed = true;
        }
    }
    if (focused && !readonly)
    {
        ImGui::SetKeyOwner(ImGuiKey_LeftArrow, base);
        ImGui::SetKeyOwner(ImGuiKey_RightArrow, base);
        float nv = *value;
        if (ImGui::IsKeyPressed(ImGuiKey_LeftArrow, true))  nv -= step;
        if (ImGui::IsKeyPressed(ImGuiKey_RightArrow, true)) nv += step;
        if (ImGui::IsKeyPressed(ImGuiKey_Home, false))      nv = 0.0f;
        if (ImGui::IsKeyPressed(ImGuiKey_End, false))       nv = (float)max_stars;
        nv = ImClamp(nv, 0.0f, (float)max_stars);
        if (nv != *value)
        {
            *value = nv;
            changed = true;
        }
    }

    const float target = (preview > 0.0f) ? preview : *value;
    const float shown = EaseAnim(Mix2(base, 1), target, 18.0f);
    const float ah = EaseAnim(Mix2(base, 2), hovered ? 1.0f : 0.0f);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const float radius = star_sz * 0.5f;
    const ImU32 fill_col = U32(Mix(g_palette.Accent, g_palette.AccentHover, ah));
    const ImU32 empty_col = U32(Mix(g_palette.TextSecondary, g_palette.TextTertiary, 0.35f));
    const float thick = ImMax(1.0f, Sc(1.4f));
    for (int i = 0; i < max_stars; ++i)
    {
        const ImVec2 c(r.Min.x + cell * ((float)i + 0.5f), r.GetCenter().y);
        OutlineStar(dl, c, radius, empty_col, thick);
        float frac = ImClamp(shown - (float)i, 0.0f, 1.0f);
        if (frac > 0.0f)
        {
            dl->PushClipRect(ImVec2(c.x - radius - 1.0f, c.y - radius - 1.0f),
                             ImVec2(c.x - radius + 2.0f * radius * frac, c.y + radius + 1.0f), true);
            FillStar(dl, c, radius, fill_col);
            dl->PopClipRect();
        }
    }
    if (focused)
        DrawFocusRingAt(r, Sc(g_metrics.CornerRadius));
    ImGui::PopID();
    return changed;
}

} // namespace

bool RatingControl(const char* id, float* value, int max_stars, bool allow_half, bool readonly)
{
    return RatingCore(id, value, max_stars, allow_half, readonly);
}

bool RatingControl(const char* id, int* value, int max_stars, bool readonly)
{
    if (value == nullptr)
        return false;
    float v = (float)*value;
    const bool changed = RatingCore(id, &v, max_stars, false, readonly);
    if (changed)
        *value = (int)(v + (v >= 0.0f ? 0.5f : -0.5f));
    return changed;
}

} // namespace Fluent
