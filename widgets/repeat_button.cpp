// widgets/repeat_button.cpp - 长按连发按钮实现
#include "im_fluent_internal.h"

namespace Fluent {
using namespace Detail;

bool RepeatButtonEx(const char* label, ButtonVariant variant, const ImVec2& size_arg, float delay, float interval)
{
    const ImVec2 tsz = ImGui::CalcTextSize(label, nullptr, true);
    const float pad_x = Sc(g_metrics.ButtonPadX);
    ImVec2 size(tsz.x + pad_x * 2.0f + Sc(2.0f), ImMax(tsz.y + Sc(6.0f), Sc(g_metrics.ControlHeight)));
    if (size_arg.x != 0.0f) size.x = ImGui::CalcItemSize(size_arg, 10.0f, 10.0f).x;
    if (size_arg.y != 0.0f) size.y = size_arg.y;

    const bool clicked = ImGui::InvisibleButton(label, size, ImGuiButtonFlags_EnableNav | ImGuiButtonFlags_PressedOnClick);
    const ImGuiID id = ImGui::GetID(label);
    const bool active = ImGui::IsItemActive();
    ImGuiStorage* st = ImGui::GetStateStorage();
    const ImGuiID key_timer = Mix2(id, 11);
    const ImGuiID key_repeating = Mix2(id, 12);

    bool emit = clicked;
    if (clicked)
    {
        st->SetFloat(key_timer, 0.0f);
        st->SetBool(key_repeating, false);
    }
    else if (active)
    {
        float timer = st->GetFloat(key_timer, 0.0f) + ImClamp(ImGui::GetIO().DeltaTime, 0.0f, 0.1f);
        bool repeating = st->GetBool(key_repeating, false);
        const float threshold = repeating ? ImMax(0.01f, interval) : ImMax(0.0f, delay);
        if (timer >= threshold)
        {
            emit = true;
            timer = 0.0f;
            repeating = true;
            st->SetBool(key_repeating, true);
        }
        st->SetFloat(key_timer, timer);
    }
    else
    {
        st->SetFloat(key_timer, 0.0f);
        st->SetBool(key_repeating, false);
    }

    const bool hovered = ImGui::IsItemHovered();
    const bool held = ImGui::IsItemActive();
    const float ah = EaseAnim(Mix2(id, 1), (hovered && !held) ? 1.0f : 0.0f);
    const float ap = EaseAnim(Mix2(id, 2), held ? 1.0f : 0.0f);

    ImVec4 bg, bg_h, bg_p, txt = g_palette.TextPrimary;
    ImVec4 border = g_palette.ControlBorder, border_bottom = g_palette.ControlBorderBottom;
    switch (variant)
    {
    case ButtonVariant::Standard:
        bg = g_palette.ControlFill; bg_h = g_palette.ControlFillHover; bg_p = g_palette.ControlFillPressed;
        break;
    case ButtonVariant::Accent:
        bg = g_palette.Accent; bg_h = g_palette.AccentHover; bg_p = g_palette.AccentPressed;
        txt = g_palette.TextOnAccent;
        border = WithAlpha(g_palette.Accent, 0.30f);
        border_bottom = ImVec4(0, 0, 0, 0.25f);
        break;
    case ButtonVariant::Subtle:
        bg = ImVec4(0, 0, 0, 0); bg_h = g_palette.SubtleHover; bg_p = g_palette.SubtlePressed;
        border = border_bottom = ImVec4(0, 0, 0, 0);
        break;
    case ButtonVariant::Hyperlink:
        bg = bg_h = bg_p = ImVec4(0, 0, 0, 0);
        txt = g_palette.AccentText;
        border = border_bottom = ImVec4(0, 0, 0, 0);
        break;
    }
    const ImVec4 fill = Mix(Mix(bg, bg_h, ah), bg_p, ap);
    const ImRect r(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
    const float rounding = Sc(g_metrics.CornerRadius);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    dl->AddRectFilled(r.Min, r.Max, U32(fill), rounding);
    if (border.w > 0.004f)
    {
        const ImVec2 o(0.5f, 0.5f);
        dl->AddRect(r.Min + o, r.Max - o, U32(border), rounding, 0, ImMax(1.0f, Sc(1.0f)));
        DrawBottomBorder(dl, r, rounding, U32(border_bottom));
    }
    const ImVec2 dsz = ImGui::CalcTextSize(label, nullptr, true);
    dl->PushClipRect(r.Min + ImVec2(pad_x, 0.0f), r.Max - ImVec2(pad_x, 0.0f), true);
    dl->AddText(ImVec2(r.GetCenter().x - dsz.x * 0.5f, r.GetCenter().y - dsz.y * 0.5f), U32(txt), label);
    dl->PopClipRect();
    if (ImGui::IsItemFocused())
        DrawFocusRingAt(r, rounding);
    // 连发时按钮保持按压视觉
    if (emit && held && !clicked)
        dl->AddRectFilled(r.Min, r.Max, U32(WithAlpha(g_palette.SubtlePressed, 0.6f)), rounding);
    return emit;
}

bool RepeatButton(const char* label, ButtonVariant variant, float delay, float interval)
{
    return RepeatButtonEx(label, variant, ImVec2(0, 0), delay, interval);
}

} // namespace Fluent
