// widgets/list_view.h - ListView: 单选/多选、Ctrl+Shift 区间选择、键盘导航的列表容器
#ifndef IM_FLUENT_WIDGET_LIST_VIEW_H
#define IM_FLUENT_WIDGET_LIST_VIEW_H

namespace Fluent {

// 列表容器(卡片式滚动区)。selection 由调用方持有, 可直接使用 ImGui::ImGuiSelectionBasicStorage
// (默认拿条目索引当存储 id); 传 nullptr 表示仅显示列表、不维护选中集合。
// multi_select=true 时启用 ImGui 多选行为: Ctrl+点击切换、Shift+点击区间、Ctrl+A 全选、
// 方向键/回车/空格导航(1.93 的 ImGuiMultiSelect); false 时走单选。
// item_count 为 -1(默认)时未知总数, 此时 Ctrl+A 不启用; 需要 Ctrl+A 请传条目总数。
// 与 BeginCard 一致: BeginListView 返回 false 时仍必须调用 EndListView()。
IMGUI_API bool BeginListView(const char* id, const ImVec2& size = ImVec2(0, 0),
                             ImGuiSelectionBasicStorage* selection = nullptr, bool multi_select = true,
                             int item_count = -1);
IMGUI_API void EndListView();

// 列表条目。index 必须在同一次 Begin/End 内唯一, 并作为 selection 的存储 id(index -> index)。
// 返回 true 表示条目被点击/激活。选中态由 selection 维护并自动与上方 multi-select 行为同步。
// glyph 非 0 时在文字左侧画图标。
IMGUI_API bool ListViewItem(int index, const char* label, ImGuiSelectionBasicStorage* selection = nullptr,
                            ImWchar glyph = 0);

// 便捷查询: 选中数量与索引是否选中(selection 为空时返回 0/false)。
IMGUI_API int  ListViewSelectionCount(const ImGuiSelectionBasicStorage* selection);
IMGUI_API bool ListViewIsSelected(const ImGuiSelectionBasicStorage* selection, int index);

// 虚拟化列表: 用 ImGuiListClipper 只对可见区间 [first, last) 调用 draw_item(内部画
// ListViewItem 或自定义行即可, 每项仍要调用 ListViewItem 才会参与选择/键盘导航)。
// draw_item 返回 true 表示该条目被点击; ListViewVirtual 把该下标作为返回值(没有则 -1)。
// 适用于成千上万项的数据源; count 必须等于实际条目总数。
typedef bool (*ListViewDrawItemFn)(int index, void* user_data);
IMGUI_API int ListViewVirtual(const char* id, int count, const ImVec2& size,
                              ImGuiSelectionBasicStorage* selection, bool multi_select,
                              ListViewDrawItemFn draw_item, void* user_data = nullptr);

} // namespace Fluent
#endif
