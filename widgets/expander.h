// widgets/expander.h - WinUI Expander(卡片式折叠面板)
#ifndef IM_FLUENT_WIDGET_EXPANDER_H
#define IM_FLUENT_WIDGET_EXPANDER_H

namespace Fluent {

// 卡片式折叠面板: 左侧图标/标题/副标题、右侧旋转箭头, 折叠时可在箭头左侧显示摘要文字 summary;
// 展开后内容区域自动撑高并有统一内边距。
// 开关状态按 id 存在 ImGuiStorage(default_open 只在第一次出现时生效)。
// 返回 true 表示当前展开, 此时调用方画完内容后必须调 EndExpander(); 返回 false 时也要调
// EndExpander()(内部自行判空), 与 BeginCard 的约定一致。
IMGUI_API bool BeginExpander(const char* id, const char* title, const char* subtitle = nullptr,
                             bool default_open = false, ImWchar glyph = 0, const char* summary = nullptr);
IMGUI_API void EndExpander();

} // namespace Fluent
#endif
