// widgets/range_slider.cpp - 双滑块范围选择实现
#include "im_fluent_internal.h"
#include <type_traits>

namespace Fluent {
using namespace Detail;

namespace {

template <typename T>
bool RangeSliderCore(const char* label, T* v_min, T* v_max, T lo, T hi, const char* fmt)
{
    if (v_min == nullptr || v_max == nullptr)
        return false;
    const char* id_src = label ? label : "##fluent_range_slider";
    const float w = ImMax(ImGui::CalcItemWidth(), Sc(160.0f));
    const double dlo = (double)lo, dhi = (double)hi;
    if (dhi < dlo) return false;

    // 夹取并保持 v_min <= v_max
    if ((double)*v_min < dlo) *v_min = lo;
    if ((double)*v_max > dhi) *v_max = hi;
    if ((double)*v_min > dhi) *v_min = hi;
    if ((double)*v_max < dlo) *v_max = lo;
    if ((double)*v_min > (double)*v_max)
    {
        if ((double)*v_min > dhi) *v_min = *v_max;
        else *v_max = *v_min;
    }

    char text_lo[64], text_hi[64], text_all[160];
    ImFormatString(text_lo, IM_COUNTOF(text_lo), fmt, *v_min);
    ImFormatString(text_hi, IM_COUNTOF(text_hi), fmt, *v_max);
    ImFormatString(text_all, IM_COUNTOF(text_all), "%s - %s", text_lo, text_hi);

    const ImVec2 hp = ImGui::GetCursorScreenPos();
    ImGui::Dummy(ImVec2(w, ImGui::GetTextLineHeight()));
    if (label && label[0])
    {
        ImGui::PushStyleColor(ImGuiCol_Text, g_palette.TextPrimary);
        ImGui::RenderText(hp, label, nullptr, true);
        ImGui::PopStyleColor();
    }
    {
        const ImVec2 vsz = ImGui::CalcTextSize(text_all, nullptr, true);
        ImGui::PushStyleColor(ImGuiCol_Text, g_palette.TextSecondary);
        ImGui::RenderText(ImVec2(hp.x + w - vsz.x, hp.y), text_all, nullptr, true);
        ImGui::PopStyleColor();
    }

    const ImGuiID id = ImGui::GetID(id_src);
    const float thumb_r = Sc(g_metrics.SliderThumbRadius);
    const float row_h = ImMax(Sc(28.0f), thumb_r * 2.0f + Sc(4.0f));
    const bool pressed = ImGui::InvisibleButton(id_src, ImVec2(w, row_h), ImGuiButtonFlags_EnableNav);
    (void)pressed;
    const bool hovered = ImGui::IsItemHovered();
    const bool held = ImGui::IsItemActive();
    const bool focused = ImGui::IsItemFocused();
    const ImVec2 p = ImGui::GetItemRectMin();
    const ImVec2 m(p.x + w, p.y + row_h);
    const float x0 = p.x + thumb_r, x1 = m.x - thumb_r;
    const float cy = p.y + row_h * 0.5f;
    const double span = dhi - dlo;
    ImGuiStorage* st = ImGui::GetStateStorage();
    const ImGuiID active_key = Mix2(id, 7);
    int active = st->GetInt(active_key, -1);

    auto ToX = [&](double v) -> float
    {
        const float t = span != 0.0 ? (float)ImClamp((v - dlo) / span, 0.0, 1.0) : 0.0f;
        return ImLerp(x0, x1, t);
    };
    auto CommitInt = [&](double nv) -> T
    {
        const long long iv = (long long)(nv + (nv >= 0.0 ? 0.5 : -0.5));
        return (T)ImClamp(iv, (long long)lo, (long long)hi);
    };

    bool changed = false;
    auto ApplyValue = [&](int handle, double nv) -> bool
    {
        nv = ImClamp(nv, dlo, dhi);
        if constexpr (std::is_integral<T>::value)
        {
            const T tv = CommitInt(nv);
            if (handle == 0)
            {
                if (tv > *v_max) return false;
                if (tv != *v_min) { *v_min = tv; return true; }
            }
            else
            {
                if (tv < *v_min) return false;
                if (tv != *v_max) { *v_max = tv; return true; }
            }
        }
        else
        {
            const T tv = (T)nv;
            if (handle == 0)
            {
                if (tv > *v_max) return false;
                if (tv != *v_min) { *v_min = tv; return true; }
            }
            else
            {
                if (tv < *v_min) return false;
                if (tv != *v_max) { *v_max = tv; return true; }
            }
        }
        return false;
    };

    // 点击时选最近的滑块; 按住拖动只移动它
    if (hovered && ImGui::IsMouseClicked(ImGuiMouseButton_Left))
    {
        const float mx = ImGui::GetMousePos().x;
        const float d0 = fabsf(mx - ToX((double)*v_min));
        const float d1 = fabsf(mx - ToX((double)*v_max));
        active = (d0 <= d1) ? 0 : 1;
        st->SetInt(active_key, active);
    }
    if (held && active >= 0 && span != 0.0 && ImGui::IsMouseDown(ImGuiMouseButton_Left))
    {
        const double tg = ImClamp((double)(ImGui::GetMousePos().x - x0) / (double)(x1 - x0), 0.0, 1.0);
        if (ApplyValue(active, dlo + tg * span))
            changed = true;
    }
    if (!held)
        st->SetInt(active_key, -1);

    if (focused && span != 0.0)
    {
        ImGui::SetKeyOwner(ImGuiKey_LeftArrow, id);
        ImGui::SetKeyOwner(ImGuiKey_RightArrow, id);
        ImGui::SetKeyOwner(ImGuiKey_Home, id);
        ImGui::SetKeyOwner(ImGuiKey_End, id);
        double step = span / 100.0;
        if constexpr (std::is_integral<T>::value)
            step = ImMax(1.0, (double)(long long)(step + 0.5));
        const int handle = ImGui::GetIO().KeyShift ? 1 : 0;
        double nv = handle == 0 ? (double)*v_min : (double)*v_max;
        if (ImGui::IsKeyPressed(ImGuiKey_LeftArrow, true)) nv -= step;
        if (ImGui::IsKeyPressed(ImGuiKey_RightArrow, true)) nv += step;
        if (ImGui::IsKeyPressed(ImGuiKey_Home, false)) nv = dlo;
        if (ImGui::IsKeyPressed(ImGuiKey_End, false)) nv = dhi;
        if (ApplyValue(handle, nv))
            changed = true;
    }

    const float cx0 = ToX((double)*v_min);
    const float cx1 = ToX((double)*v_max);
    int hover_thumb = -1;
    if (hovered && !held)
    {
        const float mx = ImGui::GetMousePos().x;
        const float d0 = fabsf(mx - cx0), d1 = fabsf(mx - cx1);
        hover_thumb = (d0 <= d1) ? 0 : 1;
    }

    ImDrawList* dl = ImGui::GetWindowDrawList();
    const float th = ImMax(2.0f, Sc(g_metrics.SliderTrackHeight));
    const float tr = th * 0.5f;
    dl->AddRectFilled(ImVec2(x0 - th, cy - tr), ImVec2(x1 + th, cy + tr), U32(g_palette.SliderTrack), tr);
    dl->AddRectFilled(ImVec2(ImMin(cx0, cx1) - th, cy - tr), ImVec2(ImMax(cx0, cx1) + th, cy + tr),
                      U32(g_palette.TextPrimary), tr);

    const float ring_t = ImMax(2.0f, Sc(3.5f));
    for (int i = 0; i < 2; ++i)
    {
        const float cx = i == 0 ? cx0 : cx1;
        const bool h = (i == hover_thumb) || (held && i == active);
        const float ah = EaseAnim(Mix2(id, 10 + i), h ? 1.0f : 0.0f);
        const float ap = EaseAnim(Mix2(id, 20 + i), (held && i == active) ? 1.0f : 0.0f);
        const float rr = thumb_r * ImLerp(1.0f, 0.92f, ap);
        const ImVec4 ring_col = Mix(Mix(g_palette.Accent, g_palette.AccentHover, ah), g_palette.AccentPressed, ap);
        dl->AddCircleFilled(ImVec2(cx, cy), rr - ring_t * 0.5f, U32(g_palette.TextOnAccent), 0);
        dl->AddCircle(ImVec2(cx, cy), rr - ring_t * 0.5f, U32(ring_col), 0, ring_t);
    }
    if (focused)
        DrawFocusRingAt(ImRect(p, m), Sc(g_metrics.CornerRadius));
    return changed;
}

} // namespace

bool RangeSlider(const char* label, float* v_min, float* v_max, float lo, float hi, const char* fmt)
{
    return RangeSliderCore<float>(label, v_min, v_max, lo, hi, fmt ? fmt : "%.1f");
}

bool RangeSliderInt(const char* label, int* v_min, int* v_max, int lo, int hi, const char* fmt)
{
    return RangeSliderCore<int>(label, v_min, v_max, lo, hi, fmt ? fmt : "%d");
}

} // namespace Fluent
