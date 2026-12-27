// widgets/split_button.cpp - DropDownButton / SplitButton / ToggleSplitButton 实现
#include "im_fluent_internal.h"

namespace Fluent {
using namespace Detail;

namespace {

struct PartColors
{
    ImVec4 bg, bg_hover, bg_press, text, border, border_bottom;
};

PartColors ResolveButtonColors(ButtonVariant variant)
{
    PartColors c{};
    c.text = g_palette.TextPrimary;
    c.border = g_palette.ControlBorder;
    c.border_bottom = g_palette.ControlBorderBottom;
    switch (variant)
    {
    case ButtonVariant::Standard:
        c.bg = g_palette.ControlFill;
        c.bg_hover = g_palette.ControlFillHover;
        c.bg_press = g_palette.ControlFillPressed;
        break;
    case ButtonVariant::Accent:
        c.bg = g_palette.Accent;
        c.bg_hover = g_palette.AccentHover;
        c.bg_press = g_palette.AccentPressed;
        c.text = g_palette.TextOnAccent;
        c.border = WithAlpha(g_palette.Accent, 0.30f);
        c.border_bottom = ImVec4(0, 0, 0, 0.25f);
        break;
    case ButtonVariant::Subtle:
        c.bg = ImVec4(0, 0, 0, 0);
        c.bg_hover = g_palette.SubtleHover;
        c.bg_press = g_palette.SubtlePressed;
        c.border = c.border_bottom = ImVec4(0, 0, 0, 0);
        break;
    case ButtonVariant::Hyperlink:
        c.bg = ImVec4(0, 0, 0, 0);
        c.bg_hover = ImVec4(0, 0, 0, 0);
        c.bg_press = ImVec4(0, 0, 0, 0);
        c.text = g_palette.AccentText;
        c.border = c.border_bottom = ImVec4(0, 0, 0, 0);
        break;
    }
    return c;
}

void DrawContent(ImDrawList* dl, const ImRect& area, const char* label, ImWchar glyph, ImU32 text_col, bool chevron)
{
    const float tsz_w = ImGui::CalcTextSize(label, nullptr, true).x;
    const float text_h = ImGui::GetTextLineHeight();
    const float icon_sz = Sc(g_metrics.IconSize);
    const float gap = Sc(7.0f);
    const float icon_w = glyph != 0 ? icon_sz + gap : 0.0f;
    const float chev_w = chevron ? Sc(16.0f) : 0.0f;
    const float group_w = icon_w + tsz_w + (chev_w > 0.0f ? gap + chev_w : 0.0f);
    float x = area.GetCenter().x - group_w * 0.5f;
    if (glyph != 0)
    {
        const ImRect ir(ImVec2(x, area.GetCenter().y - icon_sz * 0.5f), ImVec2(x + icon_sz, area.GetCenter().y + icon_sz * 0.5f));
        DrawIconGlyph(ir, glyph, text_col, ImGui::GetStyle().FontSizeBase * (g_metrics.IconSize / 16.0f));
        x += icon_sz + gap;
    }
    const ImRect tr(ImVec2(x, area.GetCenter().y - text_h * 0.5f), ImVec2(x + tsz_w, area.GetCenter().y + text_h * 0.5f));
    dl->PushClipRect(area.Min, area.Max, true);
    dl->AddText(ImVec2(tr.Min.x, tr.Min.y), text_col, label);
    dl->PopClipRect();
    if (chevron)
    {
        x += tsz_w + gap;
        const ImRect cr(ImVec2(x, area.GetCenter().y - icon_sz * 0.5f), ImVec2(x + chev_w, area.GetCenter().y + icon_sz * 0.5f));
        DrawIconGlyph(cr, Icon::ChevronDown, text_col, ImGui::GetStyle().FontSizeBase * 0.85f);
    }
}

} // namespace

bool DropDownButton(const char* label, ButtonVariant variant, ImWchar glyph)
{
    const ImVec2 tsz = ImGui::CalcTextSize(label, nullptr, true);
    const float pad_x = Sc(g_metrics.ButtonPadX);
    const float icon_w = glyph != 0 ? Sc(g_metrics.IconSize) + Sc(7.0f) : 0.0f;
    const float chev_w = Sc(16.0f) + Sc(7.0f);
    const float w = tsz.x + pad_x * 2.0f + icon_w + chev_w + Sc(2.0f);
    const float h = ImMax(tsz.y + Sc(6.0f), Sc(g_metrics.ControlHeight));

    ImGui::PushID(label);
    const bool clicked = ImGui::InvisibleButton("##dropdown", ImVec2(w, h), ImGuiButtonFlags_EnableNav);
    const ImGuiID id = ImGui::GetID("##dropdown");
    const float ah = EaseAnim(Mix2(id, 1), (ImGui::IsItemHovered() && !ImGui::IsItemActive()) ? 1.0f : 0.0f);
    const float ap = EaseAnim(Mix2(id, 2), ImGui::IsItemActive() ? 1.0f : 0.0f);
    ImGui::PopID();

    const PartColors c = ResolveButtonColors(variant);
    const ImVec4 bg = Mix(Mix(c.bg, c.bg_hover, ah), c.bg_press, ap);
    const ImRect r(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
    const float rounding = Sc(g_metrics.CornerRadius);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    dl->AddRectFilled(r.Min, r.Max, U32(bg), rounding);
    if (c.border.w > 0.004f)
    {
        const ImVec2 o(0.5f, 0.5f);
        dl->AddRect(r.Min + o, r.Max - o, U32(c.border), rounding, 0, ImMax(1.0f, Sc(1.0f)));
        DrawBottomBorder(dl, r, rounding, U32(c.border_bottom));
    }
    DrawContent(dl, r, label, glyph, U32(c.text), true);
    if (ImGui::IsItemFocused())
        DrawFocusRing(r, rounding);
    return clicked;
}

static SplitButtonPart SplitButtonCore(const char* label, ButtonVariant variant, bool* toggle_value, ImWchar glyph)
{
    const ImVec2 tsz = ImGui::CalcTextSize(label, nullptr, true);
    const float pad_x = Sc(g_metrics.ButtonPadX);
    const float icon_w = glyph != 0 ? Sc(g_metrics.IconSize) + Sc(7.0f) : 0.0f;
    const float primary_w = tsz.x + pad_x * 2.0f + icon_w + Sc(2.0f);
    const float menu_w = Sc(34.0f);
    const float h = ImMax(tsz.y + Sc(6.0f), Sc(g_metrics.ControlHeight));

    ImGui::PushID(label);
    const bool primary_clicked = ImGui::InvisibleButton("##primary", ImVec2(primary_w, h), ImGuiButtonFlags_EnableNav);
    const bool primary_hovered = ImGui::IsItemHovered();
    const bool primary_held = ImGui::IsItemActive();
    const bool primary_focused = ImGui::IsItemFocused();
    const ImRect pr(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
    const ImGuiID pid = ImGui::GetID("##primary");
    ImGui::SameLine(0.0f, 0.0f);
    const bool menu_clicked = ImGui::InvisibleButton("##menu", ImVec2(menu_w, h), ImGuiButtonFlags_EnableNav);
    const bool menu_hovered = ImGui::IsItemHovered();
    const bool menu_held = ImGui::IsItemActive();
    const bool menu_focused = ImGui::IsItemFocused();
    const ImRect mr(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
    const ImGuiID mid = ImGui::GetID("##menu");
    ImGui::PopID();

    if (toggle_value && primary_clicked)
        *toggle_value = !*toggle_value;

    const float aph = EaseAnim(Mix2(pid, 1), (primary_hovered && !primary_held) ? 1.0f : 0.0f);
    const float app = EaseAnim(Mix2(pid, 2), primary_held ? 1.0f : 0.0f);
    const float amh = EaseAnim(Mix2(mid, 1), (menu_hovered && !menu_held) ? 1.0f : 0.0f);
    const float amp = EaseAnim(Mix2(mid, 2), menu_held ? 1.0f : 0.0f);
    const float asel = toggle_value ? EaseAnim(Mix2(pid, 3), *toggle_value ? 1.0f : 0.0f) : 0.0f;

    const PartColors c = ResolveButtonColors(variant);
    ImVec4 pbg = Mix(Mix(c.bg, c.bg_hover, aph), c.bg_press, app);
    ImVec4 ptxt = c.text;
    ImVec4 pborder = c.border;
    if (toggle_value)
    {
        pbg = Mix(pbg, Mix(Mix(g_palette.Accent, g_palette.AccentHover, aph), g_palette.AccentPressed, app), asel);
        ptxt = Mix(c.text, g_palette.TextOnAccent, asel);
        pborder = Mix(pborder, WithAlpha(g_palette.Accent, 0.40f), asel);
    }
    const ImVec4 mbg = Mix(Mix(c.bg, c.bg_hover, amh), c.bg_press, amp);
    const ImVec4 mtxt = c.text;
    const ImVec4 border = (variant == ButtonVariant::Hyperlink || variant == ButtonVariant::Subtle)
        ? c.border : c.border;
    const ImVec4 mtext_col = mtxt;

    const ImRect r(pr.Min, mr.Max);
    const float rounding = Sc(g_metrics.CornerRadius);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    dl->AddRectFilled(pr.Min, ImVec2(pr.Max.x + 0.5f, pr.Max.y), U32(pbg), rounding, ImDrawFlags_RoundCornersLeft);
    dl->AddRectFilled(ImVec2(mr.Min.x, mr.Min.y), mr.Max, U32(mbg), rounding, ImDrawFlags_RoundCornersRight);
    if (border.w > 0.004f)
    {
        const ImVec2 o(0.5f, 0.5f);
        dl->AddRect(r.Min + o, r.Max - o, U32(border), rounding, 0, ImMax(1.0f, Sc(1.0f)));
        DrawBottomBorder(dl, r, rounding, U32(c.border_bottom));
        dl->AddLine(ImVec2(mr.Min.x, mr.Min.y + Sc(5.0f)), ImVec2(mr.Min.x, mr.Max.y - Sc(5.0f)),
                    U32(border), ImMax(1.0f, Sc(1.0f)));
    }
    DrawContent(dl, pr, label, glyph, U32(ptxt), false);
    {
        const ImRect chev(mr.Min.x + (mr.GetWidth() - Sc(16.0f)) * 0.5f, mr.GetCenter().y - Sc(8.0f),
                          mr.Min.x + (mr.GetWidth() + Sc(16.0f)) * 0.5f, mr.GetCenter().y + Sc(8.0f));
        DrawIconGlyph(chev, Icon::ChevronDown, U32(mtext_col), ImGui::GetStyle().FontSizeBase * 0.85f);
    }
    if (primary_focused) DrawFocusRingAt(pr, rounding);
    if (menu_focused) DrawFocusRingAt(mr, rounding);

    if (primary_clicked) return SplitButtonPart::Primary;
    if (menu_clicked)    return SplitButtonPart::Menu;
    return SplitButtonPart::None;
}

SplitButtonPart SplitButton(const char* label, ButtonVariant variant, ImWchar glyph)
{
    return SplitButtonCore(label, variant, nullptr, glyph);
}

SplitButtonPart ToggleSplitButton(const char* label, bool* value, ImWchar glyph)
{
    if (value == nullptr)
        return SplitButton(nullptr, ButtonVariant::Standard, glyph);
    return SplitButtonCore(label, ButtonVariant::Standard, value, glyph);
}

} // namespace Fluent
