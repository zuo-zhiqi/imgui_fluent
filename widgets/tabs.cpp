// widgets/tabs.cpp - TabView 风格选项卡实现
#include "im_fluent_internal.h"

namespace Fluent {
using namespace Detail;

bool BeginTabBar(const char* str_id, ImGuiTabBarFlags flags)
{
    // WinUI: 选中标签顶部强调条; 标签内边距由 FramePadding 派生(1.93 已移除 TabPadding)
    flags |= ImGuiTabBarFlags_DrawSelectedOverline; // ImGui 默认关着这条强调线, 不显式开就没有
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(Sc(12.0f), Sc(7.0f)));
    ImGui::PushStyleVar(ImGuiStyleVar_TabBarOverlineSize, ImMax(2.0f, Sc(3.0f)));
    ImGui::PushStyleVar(ImGuiStyleVar_TabBorderSize, 0.0f);
    const bool open = ImGui::BeginTabBar(str_id, flags);
    if (!open)
        ImGui::PopStyleVar(3); // ImGui 约定: 返回 false 时调用方不会调 EndTabBar
    return open;
}

void EndTabBar()
{
    ImGui::EndTabBar();
    ImGui::PopStyleVar(3);
}

bool BeginTabItem(const char* label, bool* p_open, ImGuiTabItemFlags flags)
{
    return ImGui::BeginTabItem(label, p_open, flags);
}

void EndTabItem()
{
    ImGui::EndTabItem();
}

bool BeginTabItemDirty(const char* label, bool dirty, bool* p_open, ImGuiTabItemFlags flags)
{
    const bool open = ImGui::BeginTabItem(label, p_open, flags);
    if (dirty)
    {
        // BeginTabItem 之后 LastItemData 就是刚画的标签矩形, 直接在它上面叠一个圆点
        const ImRect r(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
        const float rad = ImMax(2.0f, Sc(3.0f));
        const float x = r.Max.x - Sc(p_open != NULL ? 22.0f : 12.0f);
        ImGui::GetWindowDrawList()->AddCircleFilled(ImVec2(x, r.GetCenter().y), rad,
                                                    U32(g_palette.AccentText), 16);
    }
    return open;
}

bool TabBarTrailingButton(const char* label, const char* tooltip)
{
    if (label == nullptr) label = "+";
    const bool clicked = ImGui::TabItemButton(label, ImGuiTabItemFlags_Trailing);
    if (tooltip && ImGui::IsItemHovered())
        ImGui::SetTooltip("%s", tooltip);
    return clicked;
}

bool TabBarAddButton(const char* tooltip)
{
    return TabBarTrailingButton("+##fluent_tab_add", tooltip ? tooltip : "新建标签");
}

bool TabItemRename(const char* id, char* buf, size_t buf_size, bool* editing)
{
    if (editing == nullptr || buf == nullptr || buf_size == 0)
        return false;
    if (id == nullptr) id = "##fluent_tab_rename";
    const ImRect r(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
    ImGui::PushID(id);
    const ImGuiID key = ImGui::GetID("##editing_focus");
    ImGuiStorage* st = ImGui::GetStateStorage();
    if (!*editing)
    {
        st->SetBool(key, false);
        ImGui::PopID();
        return false;
    }
    if (!st->GetBool(key, false))
    {
        ImGui::SetKeyboardFocusHere();
        st->SetBool(key, true);
    }
    const float pad = Sc(4.0f);
    const float line_h = ImGui::GetTextLineHeight();
    const ImVec2 after = ImGui::GetCursorScreenPos();
    ImGui::SetCursorScreenPos(ImVec2(r.Min.x + pad, r.Min.y + (r.GetHeight() - line_h) * 0.5f - Sc(2.0f)));
    ImGui::PushItemWidth(ImMax(Sc(60.0f), r.GetWidth() - pad * 2.0f - Sc(4.0f)));
    bool committed = false;
    const bool valid = ImGui::InputText("##rename", buf, buf_size,
                                        ImGuiInputTextFlags_EnterReturnsTrue | ImGuiInputTextFlags_AutoSelectAll);
    ImGui::PopItemWidth();
    RestoreCursorAfterOverlay(after);
    if (valid || ImGui::IsItemDeactivatedAfterEdit())
    {
        *editing = false;
        st->SetBool(key, false);
        committed = true;
    }
    else if (ImGui::IsKeyPressed(ImGuiKey_Escape, false))
    {
        *editing = false;
        st->SetBool(key, false);
    }
    ImGui::PopID();
    return committed;
}

} // namespace Fluent
