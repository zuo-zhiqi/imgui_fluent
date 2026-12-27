// widgets/table.h - WinUI DataGrid 风格表格
#ifndef IM_FLUENT_WIDGET_TABLE_H
#define IM_FLUENT_WIDGET_TABLE_H
namespace Fluent {
// 在原生 ImGui 表格基础上套用 Fluent 单元格留白与行分隔线
IMGUI_API bool BeginTable(const char* str_id, int columns, ImGuiTableFlags flags = 0,
                          const ImVec2& outer_size = ImVec2(0.0f, 0.0f), float inner_width = 0.0f);
IMGUI_API void EndTable();

// ---- 表格增强 ----
// 在 TableNextRow() 之后、TableSetColumnIndex() 之前调用: 给整行铺选中/悬停底色。
// (ImGuiTableFlags_RowBg 的默认交替底色仍然有效, 选中时会被覆盖)
IMGUI_API void TableRowTint(bool selected, bool hovered = false);

// 可点击的整行: 在 TableNextRow() 之后、画单元格内容之前调用(内部会切到第 0 列并提交
// 一个 SpanAllColumns 的 Selectable); id 需在表内唯一。返回 true 表示整行被点击。
// 行内后续的可交互控件仍然可以响应(Selectable 带了 AllowOverlap)。
IMGUI_API bool TableSelectableRow(const char* id, bool selected);

// 单元格里的 Fluent 复选框(用于表格行首勾选列)。返回 true 表示本帧状态变化。
// 与 TableSelectableRow 并用时可实现"整行点击选中 + 行首复选框切换多选"。
IMGUI_API bool TableCheckbox(const char* id, bool* checked);

enum class TableStateKind { Empty, Loading };

// 表格无数据 / 加载中的占位区(在 EndTable() 之后调用): 占满当前可用宽度并居中显示
// 图标(或旋转的加载环)与文字。height<=0 时用默认高度。
IMGUI_API void TableState(TableStateKind kind, const char* message = nullptr, float height = 0.0f);

// 分页控件(0-based page)。page_count<=1 时只显示 "第 1 / 1 页" 文本; 返回 true 表示页码变化。
IMGUI_API bool Pagination(const char* id, int* page, int page_count);

} // namespace Fluent
#endif
