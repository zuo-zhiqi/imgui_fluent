// widgets/table.h - WinUI DataGrid 风格表格
#ifndef IM_FLUENT_WIDGET_TABLE_H
#define IM_FLUENT_WIDGET_TABLE_H
namespace Fluent {
// 在原生 ImGui 表格基础上套用 Fluent 单元格留白与行分隔线
IMGUI_API bool BeginTable(const char* str_id, int columns, ImGuiTableFlags flags = 0,
                          const ImVec2& outer_size = ImVec2(0.0f, 0.0f), float inner_width = 0.0f);
IMGUI_API void EndTable();
} // namespace Fluent
#endif
