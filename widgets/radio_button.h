// widgets/radio_button.h - WinUI RadioButton
#ifndef IM_FLUENT_WIDGET_RADIO_BUTTON_H
#define IM_FLUENT_WIDGET_RADIO_BUTTON_H
namespace Fluent {
IMGUI_API bool RadioButton(const char* label, bool active);             // 手动管理分组: 返回 true 表示本项被点击
IMGUI_API bool RadioButton(const char* label, bool* value, bool v_button);
IMGUI_API bool RadioButton(const char* label, int* value, int v_button);
} // namespace Fluent
#endif
