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
// 带图标列的菜单项(图标宽度约 20 逻辑像素), shortcut 右对齐, selected 时显示对勾。
IMGUI_API bool MenuItemIcon(const char* label, ImWchar glyph, const char* shortcut = NULL,
                            bool selected = false, bool enabled = true);
// 复选菜单项: 点击切换 *selected 并返回 true(未切换返回 false)。
IMGUI_API bool MenuItemToggle(const char* label, bool* selected, const char* shortcut = NULL,
                              bool enabled = true);
// 单选菜单项: 点击把 *selected 置 true; 返回 true 表示本帧被点击。
IMGUI_API bool MenuItemRadio(const char* label, bool* selected, const char* shortcut = NULL,
                             bool enabled = true);
// 菜单里的分隔线与分组小标题。
IMGUI_API void MenuSeparator();
IMGUI_API void MenuHeader(const char* text);
IMGUI_API bool BeginPopup(const char* str_id, ImGuiWindowFlags flags = 0);
IMGUI_API bool BeginPopupContextItem(const char* str_id = NULL, ImGuiPopupFlags popup_flags = 1);
IMGUI_API void EndPopup();
IMGUI_API bool BeginTooltip();
IMGUI_API void EndTooltip();
} // namespace Fluent
#endif
