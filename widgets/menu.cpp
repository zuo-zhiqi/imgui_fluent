// widgets/menu.cpp - 菜单/弹出层 Fluent 封装实现
#include "im_fluent_internal.h"

namespace Fluent {
using namespace Detail;

// WinUI MenuFlyout: 圆角、宽松内边距、条目悬停垫色
static void PushMenuStyle()
{
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(Sc(4.0f), Sc(4.0f)));
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(Sc(10.0f), Sc(6.0f)));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(Sc(4.0f), Sc(1.0f)));
}

static void PopMenuStyle()
{
    ImGui::PopStyleVar(3);
}

bool BeginMenuBar()
{
    PushMenuStyle();
    const bool open = ImGui::BeginMenuBar();
    if (!open)
        PopMenuStyle(); // ImGui 约定: 返回 false 时不得调用 EndMenuBar
    return open;
}

void EndMenuBar()
{
    ImGui::EndMenuBar();
    PopMenuStyle();
}

bool BeginMainMenuBar()
{
    PushMenuStyle();
    const bool open = ImGui::BeginMainMenuBar();
    if (!open)
        PopMenuStyle(); // ImGui 内部已配对弹出
    return open;
}

void EndMainMenuBar()
{
    ImGui::EndMainMenuBar();
    PopMenuStyle();
}

bool BeginMenu(const char* label, bool enabled)
{
    PushMenuStyle();
    const bool open = ImGui::BeginMenu(label, enabled);
    if (!open)
        PopMenuStyle();
    return open;
}

void EndMenu()
{
    ImGui::EndMenu();
    PopMenuStyle();
}

bool MenuItem(const char* label, const char* shortcut, bool selected, bool enabled)
{
    return ImGui::MenuItem(label, shortcut, selected, enabled);
}

bool MenuItem(const char* label, const char* shortcut, bool* p_selected, bool enabled)
{
    return ImGui::MenuItem(label, shortcut, p_selected, enabled);
}

bool BeginPopup(const char* str_id, ImGuiWindowFlags flags)
{
    PushMenuStyle();
    const bool open = ImGui::BeginPopup(str_id, flags);
    if (!open)
        PopMenuStyle();
    return open;
}

bool BeginPopupContextItem(const char* str_id, ImGuiPopupFlags popup_flags)
{
    PushMenuStyle();
    const bool open = ImGui::BeginPopupContextItem(str_id, popup_flags);
    if (!open)
        PopMenuStyle();
    return open;
}

void EndPopup()
{
    ImGui::EndPopup();
    PopMenuStyle();
}

bool BeginTooltip()
{
    PushMenuStyle();
    const bool open = ImGui::BeginTooltip();
    if (!open)
        PopMenuStyle(); // ImGui 约定: 返回 false 时不得调用 EndTooltip
    return open;
}

void EndTooltip()
{
    ImGui::EndTooltip();
    PopMenuStyle();
}

} // namespace Fluent
