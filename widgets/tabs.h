// widgets/tabs.h - WinUI TabView 风格选项卡
#ifndef IM_FLUENT_WIDGET_TABS_H
#define IM_FLUENT_WIDGET_TABS_H
namespace Fluent {
IMGUI_API bool BeginTabBar(const char* str_id, ImGuiTabBarFlags flags = 0);
IMGUI_API void EndTabBar();
IMGUI_API bool BeginTabItem(const char* label, bool* p_open = NULL, ImGuiTabItemFlags flags = 0);
IMGUI_API void EndTabItem();
} // namespace Fluent
#endif
