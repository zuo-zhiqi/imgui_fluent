// widgets/toggle_switch.h - WinUI ToggleSwitch
#ifndef IM_FLUENT_WIDGET_TOGGLE_SWITCH_H
#define IM_FLUENT_WIDGET_TOGGLE_SWITCH_H
namespace Fluent {
// label 绘制在开关上方(传 NULL 则仅开关)，右侧 On/Off 文本
IMGUI_API bool ToggleSwitch(const char* label, bool* value, const char* on_text = "On", const char* off_text = "Off");
} // namespace Fluent
#endif
