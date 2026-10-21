// widgets/drag.cpp - Drag* Fluent 封装实现
#include "im_fluent_internal.h"

namespace Fluent {
using namespace Detail;

// 原生 Drag 允许按住鼠标拖动或方向键微调直接改值。这里用 ImGui 内部的只读位只拦
// DragBehavior, 临时输入框(双击/Ctrl+单击)不受影响, 于是只有编辑模式能改数值。
static ImGuiSliderFlags TextEditOnly(ImGuiSliderFlags flags)
{
    return flags | ImGuiSliderFlags_ReadOnly;
}

// Drag 未编辑时数值居中, 双击/Ctrl+单击进入的临时输入框却靠左。编辑期间放大左内边距,
// 让输入文本保持居中; 文本宽于控件时退回原生左对齐, 由 InputText 自己横向滚动。
static void PushDragPadding(const char* id_buf, ImGuiDataType type, const void* value, const char* fmt, float pad_y)
{
    const float base_pad_x = ImGui::GetStyle().FramePadding.x;
    float pad_x = base_pad_x;
    const ImGuiID id = ImGui::GetID(id_buf);
    const float w = ImGui::CalcItemWidth();
    const ImVec2 p = ImGui::GetCursorScreenPos();
    const ImRect frame_bb(p, p + ImVec2(w, ImGui::GetFontSize() + pad_y * 2.0f));
    if (EditableFieldActivating(id, frame_bb))
    {
        char text[64];
        FormatNumericText(text, IM_COUNTOF(text), type, value, fmt);
        pad_x = EditableFieldPadX(id, w, text, base_pad_x, FieldAlign::Center);
    }
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(pad_x, pad_y));
}

bool DragFloat(const char* label, float* v, float v_speed, float v_min, float v_max, const char* fmt, ImGuiSliderFlags flags)
{
    PreLabel(label);
    char id_buf[256];
    HiddenId(id_buf, IM_COUNTOF(id_buf), "fluent_dragf", label);
    const float pad_y = ImMax(4.0f, (Sc(g_metrics.ControlHeight) - ImGui::GetFontSize()) * 0.5f);
    PushDragPadding(id_buf, ImGuiDataType_Float, v, fmt, pad_y);
    const bool changed = ImGui::DragFloat(id_buf, v, v_speed, v_min, v_max, fmt, TextEditOnly(flags));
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
    PushDragPadding(id_buf, ImGuiDataType_S32, v, fmt, pad_y);
    const bool changed = ImGui::DragInt(id_buf, v, v_speed, v_min, v_max, fmt, TextEditOnly(flags));
    ImGui::PopStyleVar();
    DrawFieldUnderline(ImGui::IsItemActive() || ImGui::IsItemFocused());
    return changed;
}

} // namespace Fluent
