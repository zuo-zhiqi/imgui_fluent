// widgets/color_edit.h - WinUI 风格颜色选择(ImGui ColorEdit/ColorPicker 的 Fluent 封装)
#ifndef IM_FLUENT_WIDGET_COLOR_EDIT_H
#define IM_FLUENT_WIDGET_COLOR_EDIT_H
namespace Fluent {
IMGUI_API bool ColorEdit3(const char* label, float col[3], ImGuiColorEditFlags flags = 0);
IMGUI_API bool ColorEdit4(const char* label, float col[4], ImGuiColorEditFlags flags = 0);
IMGUI_API bool ColorPicker3(const char* label, float col[3], ImGuiColorEditFlags flags = 0);
IMGUI_API bool ColorPicker4(const char* label, float col[4], ImGuiColorEditFlags flags = 0, const float* ref_col = NULL);
} // namespace Fluent
#endif
