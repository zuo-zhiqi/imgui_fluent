// widgets/nav_pane.h - NavigationView 导航栏(左侧 + 顶部)
#ifndef IM_FLUENT_WIDGET_NAV_PANE_H
#define IM_FLUENT_WIDGET_NAV_PANE_H
namespace Fluent {

// 左侧导航栏(WinUI NavigationView, PaneDisplayMode=Left)。占满宿主窗口左侧整条高度。
// 顶部自带汉堡按钮，点击在「展开」与「紧凑(仅图标)」之间切换，宽度带过渡动画。
// expanded_width 用设计单位(以 16px 字号为基准)，会随字号/DPI 缩放。
// 要让它贴住窗口左边缘，宿主窗口需先把 ImGuiStyleVar_WindowPadding 置 0(在 Begin 前压栈)。
//
//   Fluent::BeginNavigationView("nav");
//   Fluent::NavPaneTitle("WinUI 3 演示");
//   if (Fluent::NavItem("主页", Fluent::Icon::Home, s_page == 0)) s_page = 0;
//   Fluent::NavPaneFooter(1);
//   if (Fluent::NavItem("设置", Fluent::Icon::Settings, s_page == 1)) s_page = 1;
//   Fluent::EndNavigationView();
//   ImGui::SameLine(0, 0.0f);      // 紧接着右侧内容列
//   // 内容列自带菜单栏时: ImGuiWindowFlags_MenuBar + ImGuiChildFlags_AlwaysUseWindowPadding,
//   // 否则子窗口会强制把 WindowPadding 清零, 内容会顶到导航栏边上。
IMGUI_API void BeginNavigationView(const char* id, float expanded_width = 240.0f);
IMGUI_API void EndNavigationView();

IMGUI_API void NavPaneTitle(const char* title);                                    // 面板标题，紧凑模式下隐藏
IMGUI_API bool NavItem(const char* label, ImWchar glyph = 0, bool selected = false); // 返回 true = 本次被点击
// 扩展条目: badge 非空时在右侧画小徽标; indent 为缩进层级(每级约 16 逻辑像素);
// expanded 非空时左侧显示可旋转的展开箭头, 点箭头只切换 *expanded 并返回 false, 点行本身返回 true。
// 紧凑模式下 badge/箭头/文字都隐藏, 只剩图标。
IMGUI_API bool NavItemEx(const char* label, ImWchar glyph = 0, bool selected = false,
                         const char* badge = nullptr, int indent = 0, bool* expanded = nullptr);
IMGUI_API void NavPaneFooter(int rows = 1);                                        // 预留 rows 行，使后续条目贴底

// 顶部导航栏(WinUI NavigationView, PaneDisplayMode=Top): 横向条目, 高度固定。
// Begin 返回 false 时 End 仍必须调用。条目用 NavTopItem 自动横向排列。
IMGUI_API bool BeginNavigationViewTop(const char* id, float height = 44.0f);
IMGUI_API void EndNavigationViewTop();
IMGUI_API bool NavTopItem(const char* label, ImWchar glyph = 0, bool selected = false);

// 导航搜索框(面板内或顶部栏内): 放大镜图标 + 圆角输入框, 返回 true 表示文本变化。
IMGUI_API bool NavSearchBox(const char* id, char* buf, size_t buf_size, const char* hint = "搜索");

} // namespace Fluent
#endif
