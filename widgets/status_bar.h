// widgets/status_bar.h - 窗口底部状态栏
#ifndef IM_FLUENT_WIDGET_STATUS_BAR_H
#define IM_FLUENT_WIDGET_STATUS_BAR_H
namespace Fluent {

// 状态栏容器: Begin/End 之间用 StatusBarText / StatusBarTextRight 放文本。
// 高度固定(默认 26 逻辑像素), 背景用卡片色、四周一圈分隔线。
IMGUI_API bool BeginStatusBar(const char* str_id, float height = 26.0f);
IMGUI_API void EndStatusBar();

// 左侧连续文本; 多次调用自动按 16px 间距排在同一行。
IMGUI_API void StatusBarText(const char* text);

// 右对齐文本, 一般作为状态栏最后一个元素调用。
IMGUI_API void StatusBarTextRight(const char* text);

} // namespace Fluent
#endif
