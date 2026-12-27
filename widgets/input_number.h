// widgets/input_number.h - WinUI NumberBox / 数值输入
#ifndef IM_FLUENT_WIDGET_INPUT_NUMBER_H
#define IM_FLUENT_WIDGET_INPUT_NUMBER_H
namespace Fluent {

// 标签在上、底部强调线的数值输入框(转发 ImGui::Input*)
IMGUI_API bool InputInt(const char* label, int* v, int step = 1, int step_fast = 100, ImGuiInputTextFlags flags = 0);
IMGUI_API bool InputFloat(const char* label, float* v, float step = 0.0f, float step_fast = 0.0f, const char* fmt = "%.3f", ImGuiInputTextFlags flags = 0);
IMGUI_API bool InputDouble(const char* label, double* v, double step = 0.0, double step_fast = 0.0, const char* fmt = "%.6f", ImGuiInputTextFlags flags = 0);

// WinUI NumberBox: 输入框 + 右侧上下步进按钮(按住可连续触发)
// 末尾的 status/message 可选: 非 None 时底线与底部提示按语义色显示(同 InputTextEx)。
IMGUI_API bool NumberFloat(const char* label, float* v, float step = 1.0f, float v_min = 0.0f, float v_max = 0.0f,
                           const char* fmt = "%.1f", FieldStatus status = FieldStatus::None, const char* message = nullptr);
IMGUI_API bool NumberInt(const char* label, int* v, int step = 1, int v_min = 0, int v_max = 0,
                         FieldStatus status = FieldStatus::None, const char* message = nullptr);

} // namespace Fluent
#endif
