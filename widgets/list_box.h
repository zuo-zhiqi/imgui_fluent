// widgets/list_box.h - WinUI ListView 风格列表容器
#ifndef IM_FLUENT_WIDGET_LIST_BOX_H
#define IM_FLUENT_WIDGET_LIST_BOX_H
namespace Fluent {
// 标签在上、卡片式圆角滚动容器; 内部配合 Fluent::Selectable 使用
IMGUI_API bool BeginListBox(const char* label, const ImVec2& size = ImVec2(0.0f, 0.0f));
IMGUI_API void EndListBox();
} // namespace Fluent
#endif
