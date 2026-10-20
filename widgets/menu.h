// widgets/menu.h - WinUI MenuBar / MenuFlyout 风格菜单
#ifndef IM_FLUENT_WIDGET_MENU_H
#define IM_FLUENT_WIDGET_MENU_H
namespace Fluent {
IMGUI_API bool BeginMenuBar();
IMGUI_API void EndMenuBar();
IMGUI_API bool BeginMainMenuBar();
IMGUI_API void EndMainMenuBar();
IMGUI_API bool BeginMenu(const char* label, bool enabled = true);
IMGUI_API void EndMenu();
IMGUI_API bool MenuItem(const char* label, const char* shortcut = NULL, bool selected = false, bool enabled = true);
IMGUI_API bool MenuItem(const char* label, const char* shortcut, bool* p_selected, bool enabled = true);
IMGUI_API bool BeginPopup(const char* str_id, ImGuiWindowFlags flags = 0);
IMGUI_API bool BeginPopupContextItem(const char* str_id = NULL, ImGuiPopupFlags popup_flags = 1);
IMGUI_API void EndPopup();
IMGUI_API bool BeginTooltip();
IMGUI_API void EndTooltip();
} // namespace Fluent
#endif
