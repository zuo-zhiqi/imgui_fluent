// widgets/input_text.h - WinUI TextBox
#ifndef IM_FLUENT_WIDGET_INPUT_TEXT_H
#define IM_FLUENT_WIDGET_INPUT_TEXT_H
namespace Fluent {
// 标签在上、获得焦点时底部显示强调线的文本框(转发 ImGui::InputText)
IMGUI_API bool InputText(const char* label, char* buf, size_t buf_size, ImGuiInputTextFlags flags = 0);
IMGUI_API bool InputTextMultiline(const char* label, char* buf, size_t buf_size, const ImVec2& size = ImVec2(-1.0f, 0.0f), ImGuiInputTextFlags flags = 0);
} // namespace Fluent
#endif
