// widgets/info_bar.h - WinUI InfoBar(布局流内的常驻信息条)
#ifndef IM_FLUENT_WIDGET_INFO_BAR_H
#define IM_FLUENT_WIDGET_INFO_BAR_H

#include "toast.h" // ToastVariant

namespace Fluent {

// 布局流内的常驻信息条: 严重级别底色 + 图标 + 标题 + 可断行正文 + 可选操作按钮 + 关闭按钮。
// 与 Toast/MessageBar(浮在窗口上、自动消失的队列)不同, InfoBar 占据正常布局位置、由调用方
// 保存开关状态。is_open 非空时可关闭(点关闭按钮会把 *is_open 置 false); 为空时永远显示且不可关。
// 返回 true 表示操作按钮(action_label 非空时)在本帧被点击。
// glyph 为 0 时按 variant 自动选图标(Info/Warning/Error/CheckMark)。
IMGUI_API bool InfoBar(const char* id, bool* is_open, ToastVariant variant, const char* title,
                       const char* body = nullptr, const char* action_label = nullptr,
                       ImWchar glyph = 0);

} // namespace Fluent
#endif
