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

} // namespace Fluent
