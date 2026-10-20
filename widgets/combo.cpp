// widgets/combo.cpp - WinUI ComboBox 实现
#include "im_fluent_internal.h"

namespace Fluent {
using namespace Detail;

bool BeginCombo(const char* label, const char* preview_value, ImGuiComboFlags flags)
{
    PreLabel(label);
    // 标签已由 PreLabel 绘制在上方，隐藏 ImGui 原生标签(否则控件右侧会重复显示)
    char id_buf[256];
    HiddenId(id_buf, IM_COUNTOF(id_buf), "fluent_combo", label);
    return ImGui::BeginCombo(id_buf, preview_value ? preview_value : "", flags);
}

bool BeginComboEx(const char* label, const char* preview_value, ImVec2 popup_size, ImGuiComboFlags flags)
{
    ImGui::SetNextWindowSize(popup_size, ImGuiCond_Always);
    return BeginCombo(label, preview_value, flags);
}

void EndCombo()
{
    ImGui::EndCombo();
}

} // namespace Fluent
