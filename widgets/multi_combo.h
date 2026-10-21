// widgets/multi_combo.h - 多选下拉框
#ifndef IM_FLUENT_WIDGET_MULTI_COMBO_H
#define IM_FLUENT_WIDGET_MULTI_COMBO_H
namespace Fluent {

// 下拉框内是复选框列表, 点击不会关闭弹层。selected 是长度 count 的布尔数组。
// 返回 true 表示选择发生变化。preview 非空时覆盖默认摘要(未选择 / 全部 / 前几项)。
IMGUI_API bool MultiSelectComboBox(const char* label, const char* const* items, int count,
                                   bool* selected, const char* preview = nullptr);

} // namespace Fluent
#endif
