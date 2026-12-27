// widgets/button.h - Button(4 变体) / IconButton / ToggleButton
#ifndef IM_FLUENT_WIDGET_BUTTON_H
#define IM_FLUENT_WIDGET_BUTTON_H
namespace Fluent {

IMGUI_API bool Button(const char* label, ButtonVariant variant = ButtonVariant::Standard);
IMGUI_API bool AccentButton(const char* label);
IMGUI_API bool SubtleButton(const char* label);
IMGUI_API bool HyperlinkButton(const char* label);
IMGUI_API bool ButtonEx(const char* label, ButtonVariant variant, const ImVec2& size_arg); // 可指定宽度(-1=占满)

// 图标按钮。glyph 为 Segoe Fluent Icons 码点(如 0xE713 = Settings)。str_id 兼作 tooltip 文本，
// 可为 NULL; 但同一窗口里多个同字形按钮必须传不同的 str_id(或自己 PushID), 否则 ID 冲突。
IMGUI_API bool IconButton(ImWchar glyph, const char* str_id = nullptr, const ImVec2& size = ImVec2(0, 0));

// 切换按钮。label 兼作 ID 与未选中态文本，始终不变，因此控件宽度不会随状态跳变
// (宽度取 label 与 on_label 的最大值)。on_label 为选中态文本，可为 NULL。
IMGUI_API bool ToggleButton(const char* label, bool* value, const char* on_label = nullptr, const char* off_label = nullptr);

} // namespace Fluent
#endif
