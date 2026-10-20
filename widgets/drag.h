// widgets/drag.h - WinUI 风格拖动数值控件(ImGui Drag* 的 Fluent 封装)
#ifndef IM_FLUENT_WIDGET_DRAG_H
#define IM_FLUENT_WIDGET_DRAG_H
namespace Fluent {
// 标签在上、底部强调线; 左键拖动改值, 单击可键盘输入
IMGUI_API bool DragFloat(const char* label, float* v, float v_speed = 1.0f, float v_min = 0.0f, float v_max = 0.0f, const char* fmt = "%.3f", ImGuiSliderFlags flags = 0);
IMGUI_API bool DragInt(const char* label, int* v, float v_speed = 1.0f, int v_min = 0, int v_max = 0, const char* fmt = "%d", ImGuiSliderFlags flags = 0);
} // namespace Fluent
#endif
