// widgets/drag.cpp - Drag* Fluent 封装实现
#include "im_fluent_internal.h"

namespace Fluent {
using namespace Detail;

bool DragFloat(const char* label, float* v, float v_speed, float v_min, float v_max, const char* fmt, ImGuiSliderFlags flags)
{
    PreLabel(label);
    char id_buf[256];
    HiddenId(id_buf, IM_COUNTOF(id_buf), "fluent_dragf", label);
    const float pad_y = ImMax(4.0f, (Sc(g_metrics.ControlHeight) - ImGui::GetFontSize()) * 0.5f);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(ImGui::GetStyle().FramePadding.x, pad_y));
    const bool changed = ImGui::DragFloat(id_buf, v, v_speed, v_min, v_max, fmt, flags);
    ImGui::PopStyleVar();
    DrawFieldUnderline(ImGui::IsItemActive() || ImGui::IsItemFocused());
    return changed;
}

bool DragInt(const char* label, int* v, float v_speed, int v_min, int v_max, const char* fmt, ImGuiSliderFlags flags)
{
    PreLabel(label);
    char id_buf[256];
    HiddenId(id_buf, IM_COUNTOF(id_buf), "fluent_dragi", label);
    const float pad_y = ImMax(4.0f, (Sc(g_metrics.ControlHeight) - ImGui::GetFontSize()) * 0.5f);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(ImGui::GetStyle().FramePadding.x, pad_y));
    const bool changed = ImGui::DragInt(id_buf, v, v_speed, v_min, v_max, fmt, flags);
    ImGui::PopStyleVar();
    DrawFieldUnderline(ImGui::IsItemActive() || ImGui::IsItemFocused());
    return changed;
}

} // namespace Fluent
