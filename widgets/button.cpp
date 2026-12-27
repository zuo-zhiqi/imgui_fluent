// widgets/button.cpp - 按钮族实现
#include "im_fluent_internal.h"

namespace Fluent {
using namespace Detail;

// id_label 只用于取 ID(不随显示文本变化); disp_alt 为另一状态的文本, 宽度取两者最大值避免状态切换时抖动;
// toggle_value 非空时按 WinUI ToggleButton 渲染(未选=Standard, 选中=Accent)。
static bool ButtonCore(const char* id_label, const char* disp, const char* disp_alt,
                       ButtonVariant variant, const ImVec2& size_arg, bool* toggle_value)
{
    const ImVec2 tsz = ImGui::CalcTextSize(disp, nullptr, true);
    const float pad_x = Sc(g_metrics.ButtonPadX);
    float w = tsz.x + pad_x * 2.0f + Sc(2.0f);
    if (toggle_value && disp_alt)
        w = ImMax(w, ImGui::CalcTextSize(disp_alt, nullptr, true).x + pad_x * 2.0f + Sc(2.0f));
    ImVec2 size(w, ImMax(tsz.y + Sc(6.0f), Sc(g_metrics.ControlHeight)));
    if (size_arg.x != 0.0f) size.x = ImGui::CalcItemSize(size_arg, 10.0f, 10.0f).x;
    if (size_arg.y != 0.0f) size.y = size_arg.y;

    const bool clicked = ImGui::InvisibleButton(id_label, size, ImGuiButtonFlags_EnableNav);
    if (toggle_value && clicked)
        *toggle_value = !*toggle_value;
    const bool hovered = ImGui::IsItemHovered();
    const bool held    = ImGui::IsItemActive();
    const ImGuiID id = ImGui::GetID(id_label);
    const float ah = EaseAnim(Mix2(id, 1), hovered && !held ? 1.0f : 0.0f);
    const float ap = EaseAnim(Mix2(id, 2), held ? 1.0f : 0.0f);

    ImVec4 bg(0, 0, 0, 0), bg_h(0, 0, 0, 0), bg_p(0, 0, 0, 0), txt = g_palette.TextPrimary;
    ImVec4 border = g_palette.ControlBorder, border_bottom = g_palette.ControlBorderBottom;
    switch (variant)
    {
    case ButtonVariant::Standard:
        bg = g_palette.ControlFill; bg_h = g_palette.ControlFillHover; bg_p = g_palette.ControlFillPressed;
        break;
    case ButtonVariant::Accent:
        bg = g_palette.Accent; bg_h = g_palette.AccentHover; bg_p = g_palette.AccentPressed;
        txt = g_palette.TextOnAccent;
        border = WithAlpha(g_palette.Accent, 0.30f); border_bottom = ImVec4(0, 0, 0, 0.25f);
        break;
    case ButtonVariant::Subtle:
        bg_h = g_palette.SubtleHover; bg_p = g_palette.SubtlePressed;
        border = border_bottom = ImVec4(0, 0, 0, 0);
        break;
    case ButtonVariant::Hyperlink:
        txt = g_palette.AccentText;
        border = border_bottom = ImVec4(0, 0, 0, 0);
        break;
    }

    const float ac = toggle_value ? EaseAnim(Mix2(id, 4), *toggle_value ? 1.0f : 0.0f) : 0.0f;
    if (toggle_value)
    {
        const ImVec4 off_bg = Mix(Mix(g_palette.ControlFill, g_palette.ControlFillHover, ah), g_palette.ControlFillPressed, ap);
        bg     = Mix(off_bg, Mix(g_palette.Accent, g_palette.AccentHover, ah), ac);
        border = Mix(g_palette.ControlBorder, WithAlpha(g_palette.Accent, 0.40f), ac);
        border_bottom = Mix(g_palette.ControlBorderBottom, ImVec4(0, 0, 0, 0.35f), ac);
        txt    = Mix(g_palette.TextPrimary, g_palette.TextOnAccent, ac);
    }
    else
    {
        bg = Mix(Mix(bg, bg_h, ah), bg_p, ap);
    }

    const ImRect r(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
    const float rounding = Sc(g_metrics.CornerRadius);
    ImDrawList* dl = ImGui::GetWindowDrawList();

    dl->AddRectFilled(r.Min, r.Max, U32(bg), rounding);
    if (border.w > 0.004f)
    {
        const ImVec2 o(0.5f, 0.5f);
        dl->AddRect(r.Min + o, r.Max - o, U32(border), rounding, 0, ImMax(1.0f, Sc(1.0f)));
        DrawBottomBorder(dl, r, rounding, U32(border_bottom));
    }

    const char* draw_text = (toggle_value && *toggle_value && disp_alt) ? disp_alt : disp;
    const ImVec2 dsz = ImGui::CalcTextSize(draw_text, nullptr, true);
    const ImVec2 text_pos(r.GetCenter().x - dsz.x * 0.5f, r.GetCenter().y - dsz.y * 0.5f);
    ImGui::PushStyleColor(ImGuiCol_Text, txt);
    if (variant == ButtonVariant::Hyperlink)
    {
        const float au = EaseAnim(Mix2(id, 3), hovered ? 1.0f : 0.0f);
        if (au > 0.01f)
        {
            const float uy = r.GetCenter().y + dsz.y * 0.5f + Sc(1.0f);
            dl->AddLine(ImVec2(text_pos.x, uy), ImVec2(text_pos.x + dsz.x, uy),
                        U32(WithAlpha(g_palette.AccentText, au * 0.9f)), ImMax(1.0f, Sc(1.0f)));
        }
        if (hovered)
            ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
    }
    // 固定宽度/窄按钮里标签比按钮宽时裁剪在按钮内部, 不压到相邻控件
    ImGui::RenderTextClipped(r.Min + ImVec2(pad_x, 0.0f), r.Max - ImVec2(pad_x, 0.0f),
                             draw_text, nullptr, &dsz, ImVec2(0.5f, 0.5f), nullptr);
    ImGui::PopStyleColor();
    return clicked;
}

bool Button(const char* label, ButtonVariant variant) { return ButtonCore(label, label, NULL, variant, ImVec2(0, 0), NULL); }
bool AccentButton(const char* label)    { return ButtonCore(label, label, NULL, ButtonVariant::Accent, ImVec2(0, 0), NULL); }
bool SubtleButton(const char* label)    { return ButtonCore(label, label, NULL, ButtonVariant::Subtle, ImVec2(0, 0), NULL); }
bool HyperlinkButton(const char* label) { return ButtonCore(label, label, NULL, ButtonVariant::Hyperlink, ImVec2(0, 0), NULL); }
bool ButtonEx(const char* label, ButtonVariant variant, const ImVec2& size_arg) { return ButtonCore(label, label, NULL, variant, size_arg, NULL); }

bool ToggleButton(const char* label, bool* value, const char* on_label, const char* off_label)
{
    const char* off = off_label ? off_label : label;
    return ButtonCore(label, off, on_label, ButtonVariant::Standard, ImVec2(0, 0), value);
}

bool IconButton(ImWchar glyph, const char* str_id, const ImVec2& size_arg)
{
    char utf8[5];
    EncodeUtf8(glyph, utf8);
    char id_buf[160];
    ImFormatString(id_buf, IM_COUNTOF(id_buf), "fluent_icon_%s_%s", utf8, str_id ? str_id : "");
    const char* id_src = id_buf;
    // Segoe Fluent Icons 的字形接近满 em, 按逻辑图标尺寸取字号即可; 之前乘 1.5 会让
    // IconButton 和 ToolBar 的图标比文字明显大一大圈。
    const float icon_font_size = ImGui::GetStyle().FontSizeBase * (g_metrics.IconSize / 16.0f);
    ImVec2 tsz;
    if (IconFontHasGlyph(glyph, icon_font_size))
    {
        ImGui::PushFont(g_icon_font, icon_font_size);
        tsz = ImGui::CalcTextSize(utf8);
        ImGui::PopFont();
    }
    else
        tsz = ImVec2(Sc(g_metrics.IconSize), Sc(g_metrics.IconSize));

    ImVec2 size(size_arg);
    if (size.x == 0.0f) size.x = ImMax(Sc(36.0f), tsz.x + Sc(10.0f));
    if (size.y == 0.0f) size.y = Sc(36.0f);

    const bool pressed = ImGui::InvisibleButton(id_src, size, ImGuiButtonFlags_EnableNav);
    const ImGuiID id = ImGui::GetID(id_src);
    const float ah = EaseAnim(Mix2(id, 1), (ImGui::IsItemHovered() && !ImGui::IsItemActive()) ? 1.0f : 0.0f);
    const float ap = EaseAnim(Mix2(id, 2), ImGui::IsItemActive() ? 1.0f : 0.0f);

    const ImRect r(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
    ImDrawList* dl = ImGui::GetWindowDrawList();
    dl->AddRectFilled(r.Min, r.Max, U32(Mix(Mix(ImVec4(0, 0, 0, 0), g_palette.SubtleHover, ah), g_palette.SubtlePressed, ap)), Sc(g_metrics.CornerRadius));

    DrawIconGlyph(r, glyph, U32(g_palette.TextPrimary), icon_font_size);

    if (str_id && ImGui::IsItemHovered())
        ImGui::SetTooltip("%s", str_id);
    return pressed;
}

} // namespace Fluent
