// widgets/tool_bar.h - 工具栏与带图标/下拉箭头的工具按钮
#ifndef IM_FLUENT_WIDGET_TOOL_BAR_H
#define IM_FLUENT_WIDGET_TOOL_BAR_H
namespace Fluent {

// 工具栏容器: 高度固定(默认 40 逻辑像素), 背景为卡片色。
// 内部连续调用 ToolButton / ToolBarSeparator 会自动横向排版。
IMGUI_API bool BeginToolBar(const char* str_id, float height = 40.0f);
IMGUI_API void EndToolBar();

// 工具按钮: 可选图标字形 + 文本 + 下拉箭头。selected 非空时按选中态渲染。
// has_menu 只负责画右侧箭头, 点击返回 true 后由调用方自行 OpenPopup。
IMGUI_API bool ToolButton(const char* label, ImWchar glyph = 0, bool selected = false,
                          bool has_menu = false, const ImVec2& size = ImVec2(0, 0));

// 工具栏里的竖直分隔线。
IMGUI_API void ToolBarSeparator();

} // namespace Fluent
#endif
