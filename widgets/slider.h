// widgets/slider.h - WinUI Slider
#ifndef IM_FLUENT_WIDGET_SLIDER_H
#define IM_FLUENT_WIDGET_SLIDER_H
namespace Fluent {
// 标签在上、数值右对齐，轨道 + 圆形滑珠。支持鼠标、方向键/PageUp/PageDown/Home/End。
// 同一窗口里多个 label 为 NULL 的 Slider 需要自己 PushID, 否则共享 "##fluent_slider"。
IMGUI_API bool SliderFloat(const char* label, float* v, float v_min, float v_max, const char* fmt = "%.1f");
IMGUI_API bool SliderInt(const char* label, int* v, int v_min, int v_max, const char* fmt = "%d");
} // namespace Fluent
#endif
