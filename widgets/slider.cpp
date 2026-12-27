// widgets/slider.cpp - WinUI Slider 实现
#include "im_fluent_internal.h"
#include <type_traits>

namespace Fluent {
using namespace Detail;

template <typename T>
static bool SliderCore(const char* label, T* v, T v_min, T v_max, const char* fmt, const char* value_text)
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

    const ImGuiID id = ImGui::GetID(id_src);
    const float thumb_r = Sc(g_metrics.SliderThumbRadius);
    const float row_h = ImMax(Sc(28.0f), thumb_r * 2.0f + Sc(4.0f));
    const ImVec2 track_pos = ImGui::GetCursorScreenPos();
    const ImRect full_bb(hp, track_pos + ImVec2(w, row_h));

    // Ctrl+点击进入行内数值编辑(与原生 Slider 一致); 编辑期间用 ImGui 的临时输入框覆盖整条控件
    const bool ctrl_click = ImGui::IsWindowHovered() && ImGui::IsMouseHoveringRect(full_bb.Min, full_bb.Max) &&
                            ImGui::IsMouseClicked(0) && ImGui::GetIO().KeyCtrl;
    if (ctrl_click || ImGui::TempInputIsActive(id))
    {
        if (ctrl_click)
            ImGui::ClearActiveID();
        ImGui::Dummy(ImVec2(w, row_h)); // 占位, 保持后续控件布局稳定
        bool edited = false;
        if constexpr (std::is_integral<T>::value)
            edited = ImGui::TempInputScalar(full_bb, id, id_src, ImGuiDataType_S32, v, fmt, &v_min, &v_max);
        else
            edited = ImGui::TempInputScalar(full_bb, id, id_src, ImGuiDataType_Float, v, fmt, &v_min, &v_max);
        return edited;
    }

    const bool pressed = ImGui::InvisibleButton(id_src, ImVec2(w, row_h), ImGuiButtonFlags_EnableNav);
    const bool hovered = ImGui::IsItemHovered();
    const bool held = ImGui::IsItemActive();
    const bool focused = ImGui::IsItemFocused();
    (void)pressed;

    const ImVec2 p = ImGui::GetItemRectMin();
    const ImVec2 m(p.x + w, p.y + row_h);
    const float x0 = p.x + thumb_r, x1 = m.x - thumb_r;
    const float cy = p.y + row_h * 0.5f;

    const double vmin = (double)v_min;
    const double vmax = (double)v_max;
    const double span = vmax - vmin;
    bool changed = false;

    auto commit = [&](double nv) -> bool
    {
        nv = ImClamp(nv, vmin, vmax);
        if constexpr (std::is_integral<T>::value)
        {
            // 先算成 long long 再夹紧, 避免 float->int 越界转换(UB)
            const long long iv = (long long)(nv + (nv >= 0.0 ? 0.5 : -0.5));
            const T tv = (T)ImClamp(iv, (long long)v_min, (long long)v_max);
            if (tv != *v) { *v = tv; return true; }
            return false;
        }
        else
        {
            const T tv = (T)nv;
            if (tv != *v) { *v = tv; return true; }
            return false;
        }
    };

    if (held && ImGui::IsMouseDown(ImGuiMouseButton_Left) && x1 > x0 && span != 0.0)
    {
        const double tg = ImClamp((double)(ImGui::GetMousePos().x - x0) / (double)(x1 - x0), 0.0, 1.0);
        if (commit(vmin + tg * span))
            changed = true;
    }

    if (focused)
    {
        // 键盘: 左右/上下方向键微调, PageUp/PageDown 大步, Home/End 到两端
        ImGui::SetKeyOwner(ImGuiKey_LeftArrow, id);
        ImGui::SetKeyOwner(ImGuiKey_RightArrow, id);
        ImGui::SetKeyOwner(ImGuiKey_PageUp, id);
        ImGui::SetKeyOwner(ImGuiKey_PageDown, id);
        ImGui::SetKeyOwner(ImGuiKey_Home, id);
        ImGui::SetKeyOwner(ImGuiKey_End, id);
        double step = span / 100.0;
        if constexpr (std::is_integral<T>::value)
            step = ImMax(1.0, (double)(long long)(step + 0.5));
        if (span != 0.0)
        {
            double nv = (double)*v;
            if (ImGui::IsKeyPressed(ImGuiKey_LeftArrow, true))  nv -= step;
            if (ImGui::IsKeyPressed(ImGuiKey_RightArrow, true)) nv += step;
            if (ImGui::IsKeyPressed(ImGuiKey_PageDown, true))   nv -= step * 10.0;
            if (ImGui::IsKeyPressed(ImGuiKey_PageUp, true))     nv += step * 10.0;
            if (ImGui::IsKeyPressed(ImGuiKey_Home, false))      nv = vmin;
            if (ImGui::IsKeyPressed(ImGuiKey_End, false))       nv = vmax;
            if (commit(nv))
                changed = true;
        }
    }

    const float tg_thumb = (span != 0.0) ? (float)ImClamp(((double)*v - vmin) / span, 0.0, 1.0) : 0.0f;
    const float cx = ImLerp(x0, x1, tg_thumb);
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

    return changed;
}

bool SliderFloat(const char* label, float* v, float v_min, float v_max, const char* fmt)
{
    char buf[64];
    ImFormatString(buf, IM_COUNTOF(buf), fmt, *v);
    return SliderCore<float>(label, v, v_min, v_max, fmt, buf);
}

bool SliderInt(const char* label, int* v, int v_min, int v_max, const char* fmt)
{
    char buf[64];
    ImFormatString(buf, IM_COUNTOF(buf), fmt, *v);
    return SliderCore<int>(label, v, v_min, v_max, fmt, buf);
}

} // namespace Fluent
