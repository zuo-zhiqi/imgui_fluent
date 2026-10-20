// widgets/color_edit.cpp - ColorEdit/ColorPicker Fluent 封装实现
#include "im_fluent_internal.h"

namespace Fluent {
using namespace Detail;

bool ColorEdit3(const char* label, float col[3], ImGuiColorEditFlags flags)
{
    PreLabel(label);
    char id_buf[256];
    HiddenId(id_buf, IM_COUNTOF(id_buf), "fluent_cedit3", label);
    const float pad_y = ImMax(4.0f, (Sc(g_metrics.ControlHeight) - ImGui::GetFontSize()) * 0.5f);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(ImGui::GetStyle().FramePadding.x, pad_y));
    const bool changed = ImGui::ColorEdit3(id_buf, col, flags);
    ImGui::PopStyleVar();
    DrawFieldUnderline(ImGui::IsItemFocused());
    return changed;
}

bool ColorEdit4(const char* label, float col[4], ImGuiColorEditFlags flags)
{
    PreLabel(label);
    char id_buf[256];
    HiddenId(id_buf, IM_COUNTOF(id_buf), "fluent_cedit4", label);
    const float pad_y = ImMax(4.0f, (Sc(g_metrics.ControlHeight) - ImGui::GetFontSize()) * 0.5f);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(ImGui::GetStyle().FramePadding.x, pad_y));
    const bool changed = ImGui::ColorEdit4(id_buf, col, flags);
    ImGui::PopStyleVar();
    DrawFieldUnderline(ImGui::IsItemFocused());
    return changed;
}

bool ColorPicker3(const char* label, float col[3], ImGuiColorEditFlags flags)
{
    PreLabel(label);
    char id_buf[256];
    HiddenId(id_buf, IM_COUNTOF(id_buf), "fluent_cpick3", label);
    return ImGui::ColorPicker3(id_buf, col, flags);
}

bool ColorPicker4(const char* label, float col[4], ImGuiColorEditFlags flags, const float* ref_col)
{
    PreLabel(label);
    char id_buf[256];
    HiddenId(id_buf, IM_COUNTOF(id_buf), "fluent_cpick4", label);
    return ImGui::ColorPicker4(id_buf, col, flags, ref_col);
}

} // namespace Fluent
