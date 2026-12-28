// widgets/command_bar.cpp - 声明式命令栏实现
#include "im_fluent_internal.h"

namespace Fluent {
using namespace Detail;

namespace {

float CommandItemWidth(const CommandBarItem& item, bool show_labels)
{
    const bool icon_only = !show_labels && item.glyph != 0;
    const float pad = Sc(9.0f);
    const float icon_sz = Sc(g_metrics.IconSize);
    if (icon_only)
        return ImMax(Sc(34.0f), icon_sz + pad * 2.0f);
    const char* text = item.label ? item.label : "";
    const float tw = ImGui::CalcTextSize(text).x;
    float w = tw + pad * 2.0f;
    if (item.glyph != 0)
        w += icon_sz + (tw > 0.0f ? Sc(6.0f) : 0.0f);
    return w;
}

void DrawCommandItem(ImDrawList* dl, const ImRect& r, const CommandBarItem& item, bool show_labels,
                     float ah, float ap, bool disabled)
{
    const float a = disabled ? ImGui::GetStyle().DisabledAlpha : 1.0f;
    // 注意: WithAlpha 是覆盖 alpha, 不是乘系数。SubtleHover/Pressed 自带很低的 alpha,
    // 之前直接 WithAlpha(token, 1.0) 把悬停底色变成了不透明纯白/纯黑, 文字都看不见了。
    const ImVec4 hover_bg = WithAlpha(g_palette.SubtleHover, g_palette.SubtleHover.w * a);
    const ImVec4 press_bg = WithAlpha(g_palette.SubtlePressed, g_palette.SubtlePressed.w * a);
    const ImVec4 fill = Mix(Mix(ImVec4(0, 0, 0, 0), hover_bg, ah), press_bg, ap);
    dl->AddRectFilled(r.Min, r.Max, U32(fill), Sc(g_metrics.CornerRadius));
    const float pad = Sc(9.0f);
    const float icon_sz = Sc(g_metrics.IconSize);
    const char* text = item.label ? item.label : "";
    const bool icon_only = !show_labels && item.glyph != 0;
    const ImVec4 txt = WithAlpha(g_palette.TextPrimary, g_palette.TextPrimary.w * a);
    if (icon_only)
    {
        const float side = ImMin(icon_sz, r.GetHeight() - Sc(10.0f));
        const ImRect ir(ImVec2(r.GetCenter().x - side * 0.5f, r.GetCenter().y - side * 0.5f),
                        ImVec2(r.GetCenter().x + side * 0.5f, r.GetCenter().y + side * 0.5f));
        DrawIconGlyph(ir, item.glyph, U32(txt), ImGui::GetStyle().FontSizeBase * (g_metrics.IconSize / 16.0f));
        return;
    }
    const float tw = ImGui::CalcTextSize(text).x;
    const float group = (item.glyph != 0 ? icon_sz + (tw > 0.0f ? Sc(6.0f) : 0.0f) : 0.0f) + tw;
    float x = r.GetCenter().x - group * 0.5f;
    if (item.glyph != 0)
    {
        const ImRect ir(ImVec2(x, r.GetCenter().y - icon_sz * 0.5f), ImVec2(x + icon_sz, r.GetCenter().y + icon_sz * 0.5f));
        DrawIconGlyph(ir, item.glyph, U32(txt),
                      ImGui::GetStyle().FontSizeBase * (g_metrics.IconSize / 16.0f));
        x += icon_sz + (tw > 0.0f ? Sc(6.0f) : 0.0f);
    }
    if (tw > 0.0f)
    {
        dl->PushClipRect(r.Min, r.Max, true);
        dl->AddText(ImVec2(x, r.GetCenter().y - ImGui::GetTextLineHeight() * 0.5f), U32(txt), text);
        dl->PopClipRect();
    }
}

} // namespace

int CommandBar(const char* id, const CommandBarItem* items, int count, bool show_labels, int* hidden_count)
{
    if (hidden_count) *hidden_count = 0;
    if (items == nullptr || count <= 0)
        return -1;
    if (id == nullptr) id = "##fluent_commandbar";
    if (count > 128) count = 128;

    ImGui::PushID(id);
    const float avail = ImGui::GetContentRegionAvail().x;
    if (avail < Sc(60.0f))
    {
        ImGui::PopID();
        return -1;
    }

    const float bar_h = Sc(40.0f);
    const float pad = Sc(9.0f);
    const float gap = Sc(2.0f);
    const float sep_w = Sc(9.0f);
    const float overflow_w = Sc(36.0f);
    const float btn_h = ImMax(Sc(32.0f), ImGui::GetTextLineHeight() + Sc(8.0f));

    float widths[128];
    int primary_ordinal[128];
    int primary_count = 0;
    bool has_secondary = false;
    for (int i = 0; i < count; ++i)
    {
        primary_ordinal[i] = primary_count;
        widths[i] = CommandItemWidth(items[i], show_labels);
        if (items[i].secondary) has_secondary = true;
        else primary_count++;
    }

    // 先算全部主命令宽度(含分隔线/间距), 放得下且没有次要命令就不需要溢出按钮
    const float usable = avail - Sc(4.0f) * 2.0f;
    float total = 0.0f;
    bool first = true;
    for (int i = 0; i < count; ++i)
    {
        if (items[i].secondary) continue;
        if (!first) total += items[i].separator_before ? sep_w : gap;
        total += widths[i];
        first = false;
    }
    const bool need_overflow = has_secondary || total > usable;
    float budget = need_overflow ? usable - overflow_w - gap : usable;
    int visible_primaries = 0;
    float used = 0.0f;
    first = true;
    for (int i = 0; i < count; ++i)
    {
        if (items[i].secondary) continue;
        const float add = (first ? 0.0f : (items[i].separator_before ? sep_w : gap)) + widths[i];
        if (visible_primaries > 0 && used + add > budget)
            break;
        used += add;
        visible_primaries++;
        first = false;
    }

    const ImVec2 p = ImGui::GetCursorScreenPos();
    const ImRect bar(p, ImVec2(p.x + avail, p.y + bar_h));
    ImGui::Dummy(ImVec2(avail, bar_h));
    const ImVec2 after = ImGui::GetCursorScreenPos();
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const float rounding = Sc(g_metrics.CornerRadius);
    dl->AddRectFilled(bar.Min, bar.Max, U32(g_palette.CardBackground), rounding);
    dl->AddRect(bar.Min + ImVec2(0.5f, 0.5f), bar.Max - ImVec2(0.5f, 0.5f), U32(g_palette.CardBorder),
                rounding, 0, ImMax(1.0f, Sc(1.0f)));

    int clicked = -1;
    float x = bar.Min.x + Sc(4.0f);
    const float by = bar.Min.y + (bar_h - btn_h) * 0.5f;
    int seen_primary = 0;
    bool drawn_any = false;
    for (int i = 0; i < count && seen_primary < visible_primaries; ++i)
    {
        if (items[i].secondary) continue;
        if (drawn_any)
        {
            if (items[i].separator_before)
            {
                const float sx = x + sep_w * 0.5f;
                dl->AddLine(ImVec2(sx, bar.Min.y + Sc(8.0f)), ImVec2(sx, bar.Max.y - Sc(8.0f)),
                            U32(g_palette.Divider), ImMax(1.0f, Sc(1.0f)));
                x += sep_w;
            }
            else
                x += gap;
        }
        ImGui::SetCursorScreenPos(ImVec2(x, by));
        ImGui::PushID(i);
        const bool pressed = ImGui::InvisibleButton("##cmd", ImVec2(widths[i], btn_h), ImGuiButtonFlags_EnableNav);
        const bool hovered = ImGui::IsItemHovered();
        const bool held = ImGui::IsItemActive();
        const bool focused = ImGui::IsItemFocused();
        const ImGuiID bid = ImGui::GetID("##cmd");
        ImGui::PopID();
        const bool disabled = !items[i].enabled;
        const float ah = EaseAnim(Mix2(bid, 1), (hovered && !held && !disabled) ? 1.0f : 0.0f);
        const float ap = EaseAnim(Mix2(bid, 2), (held && !disabled) ? 1.0f : 0.0f);
        const ImRect r(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
        DrawCommandItem(dl, r, items[i], show_labels, ah, ap, disabled);
        if (focused)
            DrawFocusRingAt(r, Sc(g_metrics.CornerRadius));
        if (hovered && !show_labels && items[i].label && items[i].label[0])
            ImGui::SetTooltip("%s", items[i].label);
        if (pressed && !disabled)
            clicked = i;
        x += widths[i];
        ++seen_primary;
        drawn_any = true;
    }

    // 溢出按钮
    int overflow_count = 0;
    for (int i = 0; i < count; ++i)
    {
        if (items[i].secondary || primary_ordinal[i] >= visible_primaries)
            overflow_count++;
    }
    if (hidden_count) *hidden_count = overflow_count;
    if (need_overflow)
    {
        const float ox = bar.Max.x - Sc(4.0f) - overflow_w;
        ImGui::SetCursorScreenPos(ImVec2(ox, by));
        const bool pressed = ImGui::InvisibleButton("##overflow_btn", ImVec2(overflow_w, btn_h), ImGuiButtonFlags_EnableNav);
        const bool hovered = ImGui::IsItemHovered();
        const bool held = ImGui::IsItemActive();
        const bool focused = ImGui::IsItemFocused();
        const ImGuiID oid = ImGui::GetID("##overflow_btn");
        const float ah = EaseAnim(Mix2(oid, 1), (hovered && !held) ? 1.0f : 0.0f);
        const float ap = EaseAnim(Mix2(oid, 2), held ? 1.0f : 0.0f);
        const ImRect r(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
        dl->AddRectFilled(r.Min, r.Max, U32(Mix(Mix(ImVec4(0, 0, 0, 0), g_palette.SubtleHover, ah), g_palette.SubtlePressed, ap)),
                          Sc(g_metrics.CornerRadius));
        DrawIconGlyph(r, Icon::More, U32(g_palette.TextPrimary), ImGui::GetStyle().FontSizeBase * 0.95f);
        if (focused)
            DrawFocusRingAt(r, Sc(g_metrics.CornerRadius));
        if (pressed)
            ImGui::OpenPopup("##overflow");
        if (Fluent::BeginPopup("##overflow"))
        {
            bool prev_any = false;
            for (int i = 0; i < count; ++i)
            {
                const bool in_overflow = items[i].secondary || primary_ordinal[i] >= visible_primaries;
                if (!in_overflow) continue;
                if (prev_any && items[i].separator_before)
                    ImGui::Separator();
                ImGui::PushID(i);
                const char* label = (items[i].label && items[i].label[0]) ? items[i].label : (items[i].id ? items[i].id : "##item");
                if (MenuItem(label, nullptr, false, items[i].enabled))
                    clicked = i;
                ImGui::PopID();
                prev_any = true;
            }
            Fluent::EndPopup();
        }
    }

    RestoreCursorAfterOverlay(after);
    ImGui::PopID();
    return clicked;
}

} // namespace Fluent
