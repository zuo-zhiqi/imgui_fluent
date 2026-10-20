// widgets/combo.h - WinUI ComboBox
#ifndef IM_FLUENT_WIDGET_COMBO_H
#define IM_FLUENT_WIDGET_COMBO_H
namespace Fluent {
IMGUI_API bool BeginCombo(const char* label, const char* preview_value, ImGuiComboFlags flags = 0);
IMGUI_API void EndCombo();
IMGUI_API bool BeginComboEx(const char* label, const char* preview_value, ImVec2 popup_size, ImGuiComboFlags flags = 0);
} // namespace Fluent
#endif
