// widgets/input_text.cpp - WinUI TextBox 实现
#include "im_fluent_internal.h"

namespace Fluent {
using namespace Detail;

bool InputText(const char* label, char* buf, size_t buf_size, ImGuiInputTextFlags flags)
{
    PreLabel(label);
    // 标签已由 PreLabel 绘制在上方, 用隐藏 id 传给原生控件(否则右侧会重复标签)
    char id_buf[256];
    HiddenId(id_buf, IM_COUNTOF(id_buf), "fluent_input", label);
    const float pad_y = ImMax(4.0f, (Sc(g_metrics.ControlHeight) - ImGui::GetFontSize()) * 0.5f);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(ImGui::GetStyle().FramePadding.x, pad_y));
    const bool changed = ImGui::InputText(id_buf, buf, buf_size, flags);
    ImGui::PopStyleVar();
    DrawFieldUnderline(ImGui::IsItemFocused());
    return changed;
}

bool InputTextMultiline(const char* label, char* buf, size_t buf_size, const ImVec2& size, ImGuiInputTextFlags flags)
{
    PreLabel(label);
    char id_buf[256];
    HiddenId(id_buf, IM_COUNTOF(id_buf), "fluent_minput", label);
    ImVec2 sz = size;
    if (sz.y == 0.0f) sz.y = ImGui::GetFontSize() * 6.0f;
    const bool changed = ImGui::InputTextMultiline(id_buf, buf, buf_size, sz, flags);
    DrawFieldUnderline(ImGui::IsItemFocused());
    return changed;
}

} // namespace Fluent
