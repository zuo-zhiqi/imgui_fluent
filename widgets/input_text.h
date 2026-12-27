// widgets/input_text.h - WinUI TextBox
#ifndef IM_FLUENT_WIDGET_INPUT_TEXT_H
#define IM_FLUENT_WIDGET_INPUT_TEXT_H

namespace Fluent {

// 字段校验状态, 配合 InputTextEx / FieldMessage 使用。
enum class FieldStatus { None, Success, Warning, Error };

struct InputTextOptions
{
    ImGuiInputTextFlags flags = 0;
    FieldStatus status = FieldStatus::None; // Error/Warning/Success 会把底线与提示文字染色
    const char* message = nullptr;          // 输入框底部提示/错误文字
    int   char_limit = 0;                   // >0 时限制字符数(按 UTF-8 码点)并显示 n/limit
    bool  clear_button = false;             // 有内容时在右侧显示清除按钮
    bool  reveal_password = false;          // flags 含 Password 时显示显隐切换按钮
};

// 标签在上、获得焦点时底部显示强调线的文本框(转发 ImGui::InputText)
IMGUI_API bool InputText(const char* label, char* buf, size_t buf_size, ImGuiInputTextFlags flags = 0);
IMGUI_API bool InputTextMultiline(const char* label, char* buf, size_t buf_size, const ImVec2& size = ImVec2(-1.0f, 0.0f), ImGuiInputTextFlags flags = 0);

// 带校验状态/提示文字/字数计数/清除与密码显隐的文本框。
// 返回 true 表示文本(或被截断后的缓冲)发生变化, 包括点清除按钮清空的那一帧。
IMGUI_API bool InputTextEx(const char* label, char* buf, size_t buf_size,
                           const InputTextOptions& options = InputTextOptions());
IMGUI_API bool InputTextMultilineEx(const char* label, char* buf, size_t buf_size,
                                    const ImVec2& size = ImVec2(-1.0f, 0.0f),
                                    const InputTextOptions& options = InputTextOptions());

// 在光标处单独画一行字段提示文字(颜色随 status 变化)。message 为空时什么也不画。
IMGUI_API void FieldMessage(FieldStatus status, const char* message);
// 状态对应色: None=TextSecondary, Success/Warning/Error=对应语义色。
IMGUI_API ImVec4 FieldStatusColor(FieldStatus status);

} // namespace Fluent
#endif
