// widgets/info_bar.cpp - InfoBar 实现
#include "im_fluent_internal.h"
#include <string.h>

namespace Fluent {
using namespace Detail;

namespace {

ImVec4 InfoBarColor(ToastVariant variant)
{
    switch (variant)
    {
    case ToastVariant::Success: return g_palette.Success;
    case ToastVariant::Warning: return g_palette.Warning;
    case ToastVariant::Error:   return g_palette.Error;
    case ToastVariant::Info:
    default:                    return g_palette.Accent;
    }
}

ImWchar InfoBarGlyph(ToastVariant variant)
{
    switch (variant)
    {
    case ToastVariant::Success: return Icon::CheckMark;
    case ToastVariant::Warning: return Icon::Warning;
    case ToastVariant::Error:   return Icon::ErrorBadge;
    case ToastVariant::Info:
    default:                    return Icon::Info;
    }
}

void DrawWrappedLine(ImDrawList* dl, ImVec2 pos, float line_h, const char* begin, const char* end,
                     ImU32 col, float clip_x0, float clip_x1)
{
    if (begin >= end)
        return;
    dl->PushClipRect(ImVec2(clip_x0, pos.y - 1.0f), ImVec2(clip_x1, pos.y + line_h + 1.0f), true);
    dl->AddText(ImVec2(pos.x, pos.y), col, begin, end);
    dl->PopClipRect();
}

} // namespace

bool InfoBar(const char* id, bool* is_open, ToastVariant variant, const char* title,
             const char* body, const char* action_label, ImWchar glyph)
{
    if (is_open && !*is_open)
        return false;
    if (title == nullptr) title = "";
    if (body == nullptr) body = "";

    const float avail_w = ImGui::GetContentRegionAvail().x;
    if (avail_w <= 1.0f)
        return false;

    ImGui::PushID(id ? id : "##fluent_infobar");
    const ImGuiID base = ImGui::GetID("##bar");

    const float pad_x = Sc(12.0f);
    const float pad_y = Sc(9.0f);
    const float icon_sz = Sc(20.0f);
    const float gap = Sc(10.0f);
    const float close_w = is_open ? Sc(28.0f) : 0.0f;
    const float action_w = (action_label && action_label[0]) ? ImGui::CalcTextSize(action_label).x + Sc(22.0f) : 0.0f;
    const float text_w = ImMax(Sc(48.0f), avail_w - pad_x * 2.0f - icon_sz - gap
                              - (action_w > 0.0f ? action_w + gap : 0.0f)
                              - (close_w > 0.0f ? close_w + gap * 0.5f : 0.0f));

    const float line_h = ImGui::GetTextLineHeight();
    const char* lines[12] = {};
    int line_count = 0;
    if (body[0] != '\0')
        line_count = WrapTextLines(body, text_w, lines, IM_COUNTOF(lines));
    line_count = ImMin(line_count, (int)IM_COUNTOF(lines));
    const bool has_body = line_count > 0;
    const float text_h = line_h + (has_body ? (float)line_count * line_h : 0.0f);
    const float row_h = ImMax(ImMax(icon_sz, text_h), Sc(24.0f));
    const float bar_h = row_h + pad_y * 2.0f;

    const ImVec2 p = ImGui::GetCursorScreenPos();
    const ImRect r(p, ImVec2(p.x + avail_w, p.y + bar_h));
    ImGui::Dummy(r.GetSize());

    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImVec4 tint = InfoBarColor(variant);
    const ImVec4 bg = Mix(g_palette.CardBackground, tint, 0.14f);
    const ImVec4 border = WithAlpha(tint, 0.35f);
    const float rounding = Sc(g_metrics.CornerRadius + 2.0f);
    dl->AddRectFilled(r.Min, r.Max, U32(bg), rounding);
    dl->AddRect(r.Min + ImVec2(0.5f, 0.5f), r.Max - ImVec2(0.5f, 0.5f), U32(border), rounding, 0, ImMax(1.0f, Sc(1.0f)));

    const ImRect icon_r(ImVec2(r.Min.x + pad_x, r.Min.y + pad_y), ImVec2(r.Min.x + pad_x + icon_sz, r.Min.y + pad_y + icon_sz));
    DrawIconGlyph(icon_r, glyph != 0 ? glyph : InfoBarGlyph(variant), U32(tint), ImGui::GetStyle().FontSizeBase * 1.15f);

    const float tx = icon_r.Max.x + gap;
    const float ty = r.Min.y + (bar_h - text_h) * 0.5f;
    if (title[0] != '\0')
    {
        ImFont* title_font = g_font_semibold ? g_font_semibold : ImGui::GetFont();
        const float title_size = ImGui::GetFontSize();
        dl->PushClipRect(ImVec2(tx, r.Min.y), ImVec2(tx + text_w, r.Max.y), true);
        dl->AddText(title_font, title_size, ImVec2(tx, ty), U32(g_palette.TextPrimary), title);
        dl->PopClipRect();
    }
    for (int i = 0; i < line_count; ++i)
    {
        const char* lb = lines[i];
        const char* le = (i + 1 < line_count) ? lines[i + 1] : body + strlen(body);
        while (le > lb && (le[-1] == '\n' || le[-1] == '\r'))
            le--;
        DrawWrappedLine(dl, ImVec2(tx, ty + line_h + (float)i * line_h), line_h, lb, le,
                        U32(g_palette.TextSecondary), tx, tx + text_w);
    }

    // 交互控件叠在最后: Dummy 已经占好布局位置, 这里临时移动光标后恢复
    const ImVec2 after = ImGui::GetCursorScreenPos();
    bool action_clicked = false;
    if (action_w > 0.0f)
    {
        const ImVec2 sz(action_w, ImMax(Sc(28.0f), ImGui::GetTextLineHeight() + Sc(8.0f)));
        const ImVec2 pos(r.Max.x - pad_x - close_w - (close_w > 0.0f ? gap * 0.5f : 0.0f) - action_w,
                         r.Min.y + (bar_h - sz.y) * 0.5f);
        ImGui::SetCursorScreenPos(pos);
        if (ImGui::InvisibleButton("##action", sz, ImGuiButtonFlags_EnableNav))
            action_clicked = true;
        const ImGuiID aid = ImGui::GetID("##action");
        const float ah = EaseAnim(Mix2(aid, 1), (ImGui::IsItemHovered() && !ImGui::IsItemActive()) ? 1.0f : 0.0f);
        const float ap = EaseAnim(Mix2(aid, 2), ImGui::IsItemActive() ? 1.0f : 0.0f);
        const ImRect ar(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
        const float br = Sc(g_metrics.CornerRadius);
        dl->AddRectFilled(ar.Min, ar.Max, U32(Mix(Mix(WithAlpha(tint, 0.14f), WithAlpha(tint, 0.26f), ah),
                                                   WithAlpha(tint, 0.36f), ap)), br);
        dl->AddRect(ar.Min + ImVec2(0.5f, 0.5f), ar.Max - ImVec2(0.5f, 0.5f), U32(WithAlpha(tint, 0.45f)), br, 0, ImMax(1.0f, Sc(1.0f)));
        dl->AddText(ImGui::GetFont(), ImGui::GetFontSize(), ImVec2(ar.GetCenter().x - ImGui::CalcTextSize(action_label).x * 0.5f,
                                                                  ar.GetCenter().y - ImGui::GetTextLineHeight() * 0.5f),
                    U32(g_palette.TextPrimary), action_label);
        if (ImGui::IsItemFocused())
            DrawFocusRingAt(ar, br);
    }
    if (is_open)
    {
        const ImVec2 sz(ImMax(Sc(28.0f), 26.0f), ImMax(Sc(28.0f), 26.0f));
        ImGui::SetCursorScreenPos(ImVec2(r.Max.x - pad_x - close_w, r.Min.y + (bar_h - sz.y) * 0.5f));
        if (ImGui::InvisibleButton("##close", sz, ImGuiButtonFlags_EnableNav))
            *is_open = false;
        const ImGuiID cid = ImGui::GetID("##close");
        const float ah = EaseAnim(Mix2(cid, 1), (ImGui::IsItemHovered() && !ImGui::IsItemActive()) ? 1.0f : 0.0f);
        const float ap = EaseAnim(Mix2(cid, 2), ImGui::IsItemActive() ? 1.0f : 0.0f);
        const ImRect cr(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
        const float br = Sc(g_metrics.CornerRadius);
        const ImVec4 cbg = Mix(Mix(ImVec4(0, 0, 0, 0), g_palette.SubtleHover, ah), g_palette.SubtlePressed, ap);
        dl->AddRectFilled(cr.Min, cr.Max, U32(cbg), br);
        DrawIconGlyph(cr, Icon::Cancel, U32(g_palette.TextSecondary), ImGui::GetStyle().FontSizeBase * 0.8f);
        if (ImGui::IsItemFocused())
            DrawFocusRingAt(cr, br);
    }
    (void)base;
    RestoreCursorAfterOverlay(after);
    ImGui::PopID();
    return action_clicked;
}

} // namespace Fluent
