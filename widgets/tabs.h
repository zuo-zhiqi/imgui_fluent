// widgets/tabs.h - WinUI TabView 风格选项卡
#ifndef IM_FLUENT_WIDGET_TABS_H
#define IM_FLUENT_WIDGET_TABS_H
namespace Fluent {
IMGUI_API bool BeginTabBar(const char* str_id, ImGuiTabBarFlags flags = 0);
IMGUI_API void EndTabBar();
IMGUI_API bool BeginTabItem(const char* label, bool* p_open = NULL, ImGuiTabItemFlags flags = 0);
IMGUI_API void EndTabItem();
// 带未保存标记的标签: dirty=true 时在标签文字右侧画一个小圆点(不影响标签 ID/宽度)。
// 其余语义与 BeginTabItem 相同: 返回 true 时需要 EndTabItem。
IMGUI_API bool BeginTabItemDirty(const char* label, bool dirty, bool* p_open = NULL,
                                 ImGuiTabItemFlags flags = 0);
// 在标签栏右端追加一个按钮式标签(例如新增标签的 "+"、更多菜单的 "..."), 返回 true 表示点击。
// 拖拽重排/溢出下拉请给 BeginTabBar 传 ImGuiTabBarFlags_Reorderable /
// ImGuiTabBarFlags_TabListPopupButton(原生能力, Fluent 包装原样转发)。
IMGUI_API bool TabBarTrailingButton(const char* label, const char* tooltip = nullptr);
IMGUI_API bool TabBarAddButton(const char* tooltip = nullptr); // 追加一个 "+" 按钮式标签
// 标签内重命名: 在最近绘制的标签(BeginTabItem / BeginTabItemDirty 之后)上覆盖一个输入框。
// *editing 由调用方置 true 开始重命名(建议由双击标签触发: BeginTabItem 后
// IsItemHovered() && IsMouseDoubleClicked(0)); 回车或失焦提交并清 *editing,
// Esc 取消并清 *editing。返回 true 表示本帧提交了(缓冲区里的新名字可写回)。
IMGUI_API bool TabItemRename(const char* id, char* buf, size_t buf_size, bool* editing);
} // namespace Fluent
#endif
