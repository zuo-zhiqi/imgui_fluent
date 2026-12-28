// widgets/table.cpp - DataGrid 风格表格实现
#include "im_fluent_internal.h"

namespace Fluent {
using namespace Detail;

bool BeginTable(const char* str_id, int columns, ImGuiTableFlags flags, const ImVec2& outer_size, float inner_width)
{
    // WinUI DataGrid: 单元格留白宽松, 行间细分隔线
    ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, ImVec2(Sc(12.0f), Sc(6.0f)));
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(ImGui::GetStyle().FramePadding.x, Sc(6.0f)));
    if ((flags & ImGuiTableFlags_Borders) == 0)
        flags |= ImGuiTableFlags_RowBg;
    const bool open = ImGui::BeginTable(str_id, columns, flags, outer_size, inner_width);
    if (!open)
        ImGui::PopStyleVar(2); // ImGui 约定: 返回 false 时不得调用 EndTable
    return open;
}

void EndTable()
{
    ImGui::EndTable();
    ImGui::PopStyleVar(2);
}

void TableRowTint(bool selected, bool hovered)
{
    if (selected)
        ImGui::TableSetBgColor(ImGuiTableBgTarget_RowBg0, U32(g_palette.SelectionFill));
    else if (hovered)
        ImGui::TableSetBgColor(ImGuiTableBgTarget_RowBg0, U32(g_palette.SubtleHover));
}

bool TableSelectableRow(const char* id, bool selected)
{
    if (id == nullptr) id = "##row";
    ImGui::TableSetColumnIndex(0);
    const ImVec2 cell_start = ImGui::GetCursorScreenPos();
    ImGui::PushID(id);
    ImGui::PushStyleColor(ImGuiCol_Header, g_palette.SelectionFill);
    ImGui::PushStyleColor(ImGuiCol_HeaderHovered, g_palette.SubtleHover);
    ImGui::PushStyleColor(ImGuiCol_HeaderActive, g_palette.SubtlePressed);
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0, 0, 0, 0));
    const bool clicked = ImGui::Selectable("##row", selected,
                                           ImGuiSelectableFlags_SpanAllColumns | ImGuiSelectableFlags_AllowOverlap |
                                           ImGuiSelectableFlags_SelectOnNav);
    ImGui::PopStyleColor(4);
    ImGui::PopID();
    // Selectable 会把第 0 列的光标推到下一行; 复原到单元格顶部, 否则后面 TableSetColumnIndex(0)
    // 的正文会掉到整行数据下面, 而第 1/2 列还在上面(同一行文字高低不齐)。
    ImGui::SetCursorScreenPos(cell_start);
    return clicked;
}

bool TableCheckbox(const char* id, bool* checked)
{
    if (checked == nullptr)
        return false;
    if (id == nullptr) id = "##table_check";
    ImGui::PushID(id);
    const float box = Fluent::Detail::Sc(18.0f);
    const float h = ImMax(box, ImGui::GetTextLineHeight());
    const bool clicked = ImGui::InvisibleButton("##check", ImVec2(box, h), ImGuiButtonFlags_EnableNav);
    const ImGuiID bid = ImGui::GetID("##check");
    if (clicked)
        *checked = !*checked;
    const bool hovered = ImGui::IsItemHovered();
    const bool held = ImGui::IsItemActive();
    const float ah = Fluent::Detail::EaseAnim(Fluent::Detail::Mix2(bid, 1), (hovered && !held) ? 1.0f : 0.0f);
    const float ac = Fluent::Detail::EaseAnim(Fluent::Detail::Mix2(bid, 2), *checked ? 1.0f : 0.0f);
    const ImRect r(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
    const ImRect br(ImVec2(r.Min.x, r.GetCenter().y - box * 0.5f), ImVec2(r.Min.x + box, r.GetCenter().y + box * 0.5f));
    const float br_round = Fluent::Detail::Sc(g_metrics.CornerRadius);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    dl->AddRectFilled(br.Min, br.Max, U32(Fluent::Detail::Mix(Fluent::Detail::Mix(g_palette.ControlFill, g_palette.ControlFillHover, ah), g_palette.Accent, ac)), br_round);
    dl->AddRect(br.Min + ImVec2(0.5f, 0.5f), br.Max - ImVec2(0.5f, 0.5f),
                U32(Fluent::Detail::Mix(g_palette.ControlBorder, g_palette.Accent, ac)), br_round, 0, ImMax(1.0f, Fluent::Detail::Sc(1.0f)));
    if (ac > 0.05f)
        Fluent::Detail::DrawIconGlyph(br, Icon::CheckMark, U32(Fluent::Detail::WithAlpha(g_palette.TextOnAccent, ac)),
                                      ImGui::GetStyle().FontSizeBase * 0.72f);
    if (ImGui::IsItemFocused())
        Fluent::Detail::DrawFocusRingAt(r, br_round);
    ImGui::PopID();
    return clicked;
}

void TableState(TableStateKind kind, const char* message, float height)
{
    if (message == nullptr) message = (kind == TableStateKind::Loading) ? "加载中..." : "暂无数据";
    const float w = ImGui::GetContentRegionAvail().x;
    const float h = height > 0.0f ? Sc(height) : Sc(120.0f);
    const ImVec2 p = ImGui::GetCursorScreenPos();
    ImGui::Dummy(ImVec2(w, h));
    const ImRect r(p, ImVec2(p.x + w, p.y + h));
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const float rounding = Sc(g_metrics.OverlayCornerRadius);
    dl->AddRectFilled(r.Min, r.Max, U32(g_palette.CardBackground), rounding);
    dl->AddRect(r.Min + ImVec2(0.5f, 0.5f), r.Max - ImVec2(0.5f, 0.5f), U32(g_palette.CardBorder), rounding, 0, ImMax(1.0f, Sc(1.0f)));

    const float line_h = ImGui::GetTextLineHeight();
    const float text_w = ImGui::CalcTextSize(message).x;
    const float gap = Sc(10.0f);
    const float icon_side = Sc(28.0f);
    const float group_h = (kind == TableStateKind::Loading ? icon_side : icon_side) + gap + line_h;
    const float y0 = r.GetCenter().y - group_h * 0.5f;
    const ImVec2 center(r.GetCenter().x, y0 + icon_side * 0.5f);
    if (kind == TableStateKind::Loading)
    {
        const float thick = ImMax(2.0f, icon_side * 0.10f);
        const float radius = icon_side * 0.5f - thick;
        const float t = (float)ImGui::GetTime();
        const float a0 = t * 4.6f;
        const float sweep = IM_PI * (1.05f + 0.55f * sinf(t * 2.4f));
        dl->PathArcTo(center, radius, a0, a0 + sweep, 40);
        dl->PathStroke(U32(g_palette.Accent), thick);
        dl->AddCircleFilled(ImVec2(center.x + cosf(a0) * radius, center.y + sinf(a0) * radius), thick * 0.5f, U32(g_palette.Accent));
    }
    else
    {
        const ImRect ir(ImVec2(center.x - icon_side * 0.5f, center.y - icon_side * 0.5f),
                        ImVec2(center.x + icon_side * 0.5f, center.y + icon_side * 0.5f));
        DrawIconGlyph(ir, Icon::Document, U32(g_palette.TextTertiary), ImGui::GetStyle().FontSizeBase * 1.5f);
    }
    dl->AddText(ImVec2(r.GetCenter().x - text_w * 0.5f, y0 + icon_side + gap), U32(g_palette.TextSecondary), message);
}

bool Pagination(const char* id, int* page, int page_count)
{
    if (page == nullptr || page_count <= 0)
        return false;
    *page = ImClamp(*page, 0, page_count - 1);
    if (id == nullptr) id = "##fluent_pagination";
    ImGui::PushID(id);
    bool changed = false;
    const float side = Sc(30.0f);
    if (page_count <= 1)
    {
        char text[64];
        ImFormatString(text, IM_COUNTOF(text), "第 %d / %d 页", *page + 1, page_count);
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted(text);
        ImGui::PopID();
        return false;
    }
    if (IconButton(Icon::ChevronLeft, "上一页", ImVec2(side, side)) && *page > 0)
    {
        (*page)--;
        changed = true;
    }
    ImGui::SameLine(0.0f, Sc(4.0f));

    const int window = ImMin(5, page_count);
    int start = ImClamp(*page - window / 2, 0, page_count - window);
    auto DrawGap = [&]()
    {
        const float gw = Sc(22.0f);
        const ImVec2 pos = ImGui::GetCursorScreenPos();
        ImGui::Dummy(ImVec2(gw, side));
        const char* dots = "...";
        const ImVec2 dsz = ImGui::CalcTextSize(dots);
        ImGui::GetWindowDrawList()->AddText(ImVec2(pos.x + (gw - dsz.x) * 0.5f, pos.y + (side - dsz.y) * 0.5f),
                                            U32(g_palette.TextSecondary), dots);
    };
    if (start > 0)
    {
        DrawGap();
        ImGui::SameLine(0.0f, Sc(4.0f));
    }
    for (int n = start; n < start + window; ++n)
    {
        char label[16];
        ImFormatString(label, IM_COUNTOF(label), "%d", n + 1);
        ImGui::PushID(n);
        const bool clicked = ButtonEx(label, n == *page ? ButtonVariant::Accent : ButtonVariant::Subtle,
                                      ImVec2(side, side));
        ImGui::PopID();
        if (clicked && n != *page)
        {
            *page = n;
            changed = true;
        }
        ImGui::SameLine(0.0f, Sc(4.0f));
    }
    if (start + window < page_count)
    {
        DrawGap();
        ImGui::SameLine(0.0f, Sc(4.0f));
    }
    if (IconButton(Icon::ChevronRight, "下一页", ImVec2(side, side)) && *page < page_count - 1)
    {
        (*page)++;
        changed = true;
    }
    ImGui::PopID();
    return changed;
}

} // namespace Fluent
