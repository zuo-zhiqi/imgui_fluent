// widgets/selectable.h - WinUI ListView 条目(悬停垫色 + 选中左侧强调条)
#ifndef IM_FLUENT_WIDGET_SELECTABLE_H
#define IM_FLUENT_WIDGET_SELECTABLE_H
namespace Fluent {
IMGUI_API bool Selectable(const char* label, bool selected = false, const ImVec2& size = ImVec2(0.0f, 0.0f));
IMGUI_API bool Selectable(const char* label, bool* p_selected, const ImVec2& size = ImVec2(0.0f, 0.0f));
} // namespace Fluent
#endif
