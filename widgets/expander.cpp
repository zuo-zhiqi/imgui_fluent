// widgets/expander.cpp - WinUI Expander 实现
#include "im_fluent_internal.h"

namespace Fluent {
using namespace Detail;

namespace {
// 当前 Expander 是否处于展开态(供 EndExpander 决定是否退出内容缩进)
bool s_expander_open = false;
} // namespace

bool BeginExpander(const char* id, const char* title, const char* subtitle, bool default_open, ImWchar glyph,
                   const char* summary)
{
    if (title == nullptr) title = "";

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(Sc(16.0f), Sc(8.0f)));
    ImGui::PushStyleColor(ImGuiCol_ChildBg, g_palette.CardBackground);
    ImGui::PushStyleColor(ImGuiCol_Border, g_palette.CardBorder);
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, Sc(g_metrics.OverlayCornerRadius));
    ImGui::PushStyleVar(ImGuiStyleVar_ChildBorderSize, ImMax(1.0f, Sc(1.0f)));
    const bool visible = ImGui::BeginChild(id, ImVec2(0.0f, 0.0f),
                                           ImGuiChildFlags_AutoResizeY | ImGuiChildFlags_Borders);
    s_expander_open = false;
    if (!visible)
        return false;

    const ImGuiID state_id = ImGui::GetID("##expander_state");
    ImGuiStorage* st = ImGui::GetStateStorage();
    bool open = st->GetBool(state_id, default_open);

    const ImVec2 avail = ImGui::GetContentRegionAvail();
    const float pad_x = Sc(4.0f);
    const float glyph_sz = glyph != 0 ? Sc(20.0f) : 0.0f;
    const float toggle_w = Sc(28.0f);
    const float line_h = ImGui::GetTextLineHeight();
    const float sub_h = (subtitle && subtitle[0]) ? ImGui::GetTextLineHeight() * 0.9f : 0.0f;
    const float text_h = line_h + (sub_h > 0.0f ? sub_h + Sc(1.0f) : 0.0f);
    const float row_h = ImMax(Sc(40.0f), text_h) + Sc(8.0f);
    const float full_w = ImMax(avail.x, Sc(120.0f));

    const ImVec2 row_pos = ImGui::GetCursorScreenPos();
    if (ImGui::InvisibleButton("##expander_header", ImVec2(full_w, row_h), ImGuiButtonFlags_EnableNav))
    {
        open = !open;
        st->SetBool(state_id, open);
    }
    const bool hovered = ImGui::IsItemHovered();
    const bool held = ImGui::IsItemActive();
    const bool focused = ImGui::IsItemFocused();
    const ImGuiID hid = ImGui::GetID("##expander_header");
    const float ah = EaseAnim(Mix2(hid, 1), (hovered && !held) ? 1.0f : 0.0f);
    const float ap = EaseAnim(Mix2(hid, 2), held ? 1.0f : 0.0f);
    const float aa = EaseAnim(Mix2(hid, 3), open ? 1.0f : 0.0f);

    const ImRect row(row_pos, ImVec2(row_pos.x + full_w, row_pos.y + row_h));
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const float rounding = Sc(g_metrics.CornerRadius);
    const ImVec4 pad = Mix(Mix(ImVec4(0, 0, 0, 0), g_palette.SubtleHover, ah), g_palette.SubtlePressed, ap);
    dl->AddRectFilled(row.Min, row.Max, U32(pad), rounding);

    float x = row.Min.x + pad_x;
    const float cy = row.GetCenter().y;
    if (glyph != 0)
    {
        const ImRect ir(ImVec2(x, cy - glyph_sz * 0.5f), ImVec2(x + glyph_sz, cy + glyph_sz * 0.5f));
        DrawIconGlyph(ir, glyph, U32(g_palette.TextSecondary), ImGui::GetStyle().FontSizeBase * 1.1f);
        x += glyph_sz + Sc(10.0f);
    }
    const float text_x = x;
    const char* shown_summary = (!open && summary && summary[0]) ? summary : nullptr;
    const float summary_w = shown_summary ? ImMin(ImGui::CalcTextSize(shown_summary).x, full_w * 0.38f) : 0.0f;
    const float text_w = ImMax(Sc(20.0f), row.Max.x - toggle_w - Sc(8.0f) - (summary_w > 0.0f ? summary_w + Sc(10.0f) : 0.0f) - x);
    dl->PushClipRect(ImVec2(text_x, row.Min.y), ImVec2(text_x + text_w, row.Max.y), true);
    {
        ImFont* title_font = g_font_semibold ? g_font_semibold : ImGui::GetFont();
        const float ts = ImGui::GetFontSize();
        const float ty = cy - text_h * 0.5f;
        dl->AddText(title_font, ts, ImVec2(text_x, ty), U32(g_palette.TextPrimary), title);
        if (subtitle && subtitle[0])
            dl->AddText(ImGui::GetFont(), ts * 0.82f, ImVec2(text_x, ty + line_h + Sc(1.0f)),
                        U32(g_palette.TextSecondary), subtitle);
    }
    dl->PopClipRect();
    if (shown_summary)
    {
        const float sx = row.Max.x - toggle_w - Sc(8.0f) - summary_w;
        const float fs = ImGui::GetFontSize() * 0.88f;
        dl->PushClipRect(ImVec2(sx, row.Min.y), ImVec2(sx + summary_w, row.Max.y), true);
        dl->AddText(ImGui::GetFont(), fs,
                    ImVec2(sx, cy - ImGui::GetTextLineHeight() * 0.44f),
                    U32(g_palette.TextSecondary), shown_summary);
        dl->PopClipRect();
    }

    // 右侧箭头: 0=右 90°=下
    {
        const ImVec2 c(row.Max.x - toggle_w * 0.5f - Sc(2.0f), cy);
        const float arrow_box = Sc(18.0f);
        DrawExpandChevron(ImRect(ImVec2(c.x - arrow_box * 0.5f, c.y - arrow_box * 0.5f),
                                 ImVec2(c.x + arrow_box * 0.5f, c.y + arrow_box * 0.5f)),
                          aa, U32(g_palette.TextSecondary),
                          ImGui::GetStyle().FontSizeBase * (g_metrics.IconSize / 16.0f));
    }
    if (focused)
        DrawFocusRing(row, rounding);

    s_expander_open = open;
    if (open)
        ImGui::Spacing();
    return open;
}

void EndExpander()
{
    ImGui::EndChild();
    ImGui::PopStyleVar(3);
    ImGui::PopStyleColor(2);
    (void)s_expander_open;
}

} // namespace Fluent
