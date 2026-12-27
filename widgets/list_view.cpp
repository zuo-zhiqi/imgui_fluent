// widgets/list_view.cpp - ListView 实现
#include "im_fluent_internal.h"

namespace Fluent {
using namespace Detail;

namespace {

struct ActiveView
{
    ImGuiContext* ctx;
    ImGuiSelectionBasicStorage* selection;
    bool opened;
    bool ms_active;
    ImGuiMultiSelectIO* io;
};

ImVector<ActiveView>& ViewStack()
{
    static ImVector<ActiveView> stack;
    return stack;
}

void SyncContext()
{
    ImVector<ActiveView>& stack = ViewStack();
    if (stack.Size > 0 && stack[stack.Size - 1].ctx != ImGui::GetCurrentContext())
        stack.resize(0);
    else if (stack.Size == 0)
    {
        // 空栈时也检查一下: 没有记录就无需处理
    }
}

} // namespace

bool BeginListView(const char* id, const ImVec2& size_arg, ImGuiSelectionBasicStorage* selection, bool multi_select,
                   int item_count)
{
    if (id == nullptr) id = "##fluent_listview";
    PreLabel(id);
    char id_buf[256];
    HiddenId(id_buf, IM_COUNTOF(id_buf), "fluent_listview", id);

    ImVec2 size = size_arg;
    if (size.x == 0.0f) size.x = ImGui::CalcItemWidth();
    if (size.y == 0.0f)
    {
        const float row_h = ImMax(Sc(34.0f), ImGui::GetTextLineHeight() + Sc(12.0f));
        size.y = row_h * 5.0f + Sc(2.0f) * 4.0f + Sc(4.0f) * 2.0f + Sc(1.0f);
    }

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(Sc(4.0f), Sc(4.0f)));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(Sc(4.0f), Sc(2.0f)));
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, Sc(g_metrics.OverlayCornerRadius));
    ImGui::PushStyleVar(ImGuiStyleVar_ChildBorderSize, ImMax(1.0f, Sc(1.0f)));
    ImGui::PushStyleColor(ImGuiCol_ChildBg, g_palette.CardBackground);
    ImGui::PushStyleColor(ImGuiCol_Border, g_palette.CardBorder);

    const bool open = ImGui::BeginChild(id_buf, size, ImGuiChildFlags_Borders,
                                        ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoScrollWithMouse);
    ActiveView view{ImGui::GetCurrentContext(), selection, open, false};
    if (open)
    {
        SmoothScrollY();
        if (selection != nullptr)
        {
            ImGuiMultiSelectFlags flags = ImGuiMultiSelectFlags_None;
            if (!multi_select)
                flags |= ImGuiMultiSelectFlags_SingleSelect;
            if (item_count <= 0)
                flags |= ImGuiMultiSelectFlags_NoSelectAll;
            ImGuiMultiSelectIO* io = ImGui::BeginMultiSelect(flags, selection->Size, item_count > 0 ? item_count : -1);
            selection->ApplyRequests(io);
            view.ms_active = true;
            view.io = io;
        }
    }
    SyncContext();
    ViewStack().push_back(view);
    return open;
}

void EndListView()
{
    ImVector<ActiveView>& stack = ViewStack();
    if (stack.Size == 0)
        return;
    const ActiveView view = stack[stack.Size - 1];
    stack.resize(stack.Size - 1);
    if (view.ctx != ImGui::GetCurrentContext())
        return;
    if (view.opened)
    {
        if (view.ms_active && view.selection != nullptr)
        {
            ImGuiMultiSelectIO* io = ImGui::EndMultiSelect();
            view.selection->ApplyRequests(io);
        }
    }
    // BeginChild 返回 false(被裁剪)时仍必须 EndChild, 这是 ImGui 的配对约定
    ImGui::EndChild();
    ImGui::PopStyleVar(4);
    ImGui::PopStyleColor(2);
}

bool ListViewItem(int index, const char* label, ImGuiSelectionBasicStorage* selection, ImWchar glyph)
{
    if (label == nullptr) label = "";
    const float row_h = ImMax(Sc(34.0f), ImGui::GetTextLineHeight() + Sc(12.0f));
    const float full_w = ImMax(ImGui::GetContentRegionAvail().x, ImGui::CalcTextSize(label).x + Sc(48.0f));
    const ImVec2 pos = ImGui::GetCursorScreenPos();
    const ImRect r(pos, ImVec2(pos.x + full_w, pos.y + row_h));
    const bool selected_before = selection != nullptr && selection->Contains((ImGuiID)index);

    ImGui::PushID(index);
    // 背景/圆角全部自己画: 原生 Selectable 只负责命中、键盘导航与多选协议
    ImGui::PushStyleColor(ImGuiCol_Header, ImVec4(0, 0, 0, 0));
    ImGui::PushStyleColor(ImGuiCol_HeaderHovered, ImVec4(0, 0, 0, 0));
    ImGui::PushStyleColor(ImGuiCol_HeaderActive, ImVec4(0, 0, 0, 0));
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, Sc(g_metrics.CornerRadius));
    if (selection != nullptr)
        ImGui::SetNextItemSelectionUserData((ImGuiSelectionUserData)index);
    const bool clicked = ImGui::Selectable("##item", selected_before, ImGuiSelectableFlags_None, ImVec2(full_w, row_h));
    const bool toggled = selection != nullptr && ImGui::IsItemToggledSelection();
    const bool hovered = ImGui::IsItemHovered();
    const bool held = ImGui::IsItemActive();
    const bool focused = ImGui::IsItemFocused();
    const ImGuiID id = ImGui::GetID("##item");
    ImGui::PopStyleVar();
    ImGui::PopStyleColor(3);
    ImGui::PopID();

    const float ah = EaseAnim(Mix2(id, 1), (hovered && !held) ? 1.0f : 0.0f);
    const float ap = EaseAnim(Mix2(id, 2), held ? 1.0f : 0.0f);
    const bool selected = selected_before || toggled;
    const float as = EaseAnim(Mix2(id, 3), selected ? 1.0f : 0.0f);

    ImDrawList* dl = ImGui::GetWindowDrawList();
    const float rounding = Sc(g_metrics.CornerRadius);
    const ImVec4 base = Mix(Mix(ImVec4(0, 0, 0, 0), g_palette.SubtleHover, ah), g_palette.SubtlePressed, ap);
    dl->AddRectFilled(r.Min, r.Max, U32(Mix(base, g_palette.SelectionFill, as)), rounding);
    if (as > 0.01f)
    {
        dl->AddRect(r.Min + ImVec2(0.5f, 0.5f), r.Max - ImVec2(0.5f, 0.5f), U32(WithAlpha(g_palette.ControlBorder, as)),
                    rounding, 0, ImMax(1.0f, Sc(1.0f)));
        const float bar_h = ImMax(Sc(12.0f), r.GetHeight() * 0.40f) * as;
        const float bar_w = ImMax(2.0f, Sc(3.0f));
        const float bx = r.Min.x + Sc(3.0f);
        dl->AddRectFilled(ImVec2(bx, r.GetCenter().y - bar_h * 0.5f), ImVec2(bx + bar_w, r.GetCenter().y + bar_h * 0.5f),
                          U32(WithAlpha(g_palette.Accent, as)), bar_w * 0.5f);
    }

    float text_x = r.Min.x + Sc(16.0f);
    const float icon_sz = Sc(16.0f);
    if (glyph != 0)
    {
        const ImRect ir(ImVec2(text_x, r.GetCenter().y - icon_sz * 0.5f), ImVec2(text_x + icon_sz, r.GetCenter().y + icon_sz * 0.5f));
        DrawIconGlyph(ir, glyph, U32(Mix(g_palette.TextSecondary, g_palette.TextPrimary, ImMax(as, ah))),
                      ImGui::GetStyle().FontSizeBase * (g_metrics.IconSize / 16.0f));
        text_x += icon_sz + Sc(10.0f);
    }
    const ImVec2 tsz = ImGui::CalcTextSize(label, nullptr, true);
    const ImVec4 text_col = Mix(g_palette.TextSecondary, g_palette.TextPrimary, ImMax(as, ah));
    dl->PushClipRect(ImVec2(text_x, r.Min.y), ImVec2(r.Max.x - Sc(8.0f), r.Max.y), true);
    dl->AddText(ImVec2(text_x, r.GetCenter().y - tsz.y * 0.5f), U32(text_col), label);
    dl->PopClipRect();
    if (focused)
        DrawFocusRingAt(r, rounding);
    return clicked;
}

int ListViewSelectionCount(const ImGuiSelectionBasicStorage* selection)
{
    return selection ? selection->Size : 0;
}

bool ListViewIsSelected(const ImGuiSelectionBasicStorage* selection, int index)
{
    return selection != nullptr && selection->Contains((ImGuiID)index);
}

int ListViewVirtual(const char* id, int count, const ImVec2& size, ImGuiSelectionBasicStorage* selection,
                    bool multi_select, ListViewDrawItemFn draw_item, void* user_data)
{
    if (draw_item == nullptr || count <= 0 || selection == nullptr)
    {
        // 没有选择需求时也允许只画: 走普通列表 + 内部循环即可
    }
    const bool open = BeginListView(id, size, selection, multi_select, count);
    int clicked = -1;
    if (open && draw_item != nullptr)
    {
        ImGuiListClipper clipper;
        const float row_h = ImMax(Sc(34.0f), ImGui::GetTextLineHeight() + Sc(12.0f));
        clipper.Begin(count, row_h + Sc(2.0f));
        ImVector<ActiveView>& stack = ViewStack();
        if (stack.Size > 0)
        {
            ActiveView& view = stack[stack.Size - 1];
            if (view.io != nullptr && view.io->RangeSrcItem != ImGuiSelectionUserData_Invalid)
                clipper.IncludeItemByIndex((int)view.io->RangeSrcItem);
        }
        while (clipper.Step())
        {
            for (int i = clipper.DisplayStart; i < clipper.DisplayEnd; ++i)
            {
                if (draw_item(i, user_data))
                    clicked = i;
            }
        }
    }
    EndListView();
    return clicked;
}

} // namespace Fluent
