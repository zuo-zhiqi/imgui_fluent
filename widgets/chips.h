// widgets/chips.h - Chips / Token 输入
#ifndef IM_FLUENT_WIDGET_CHIPS_H
#define IM_FLUENT_WIDGET_CHIPS_H

namespace Fluent {

// 一个可选中/可删除的标签。返回 true 表示标签本体被点击。
// removable=true 时右侧画 X, 点 X 会置 *remove_clicked = true(不返回 true); 调用方负责删数据。
// remove_clicked 可为 nullptr。标签用 label 作为 ID, 重复文本请自行 PushID。
IMGUI_API bool Chip(const char* label, bool selected = false, bool removable = false,
                    bool* remove_clicked = nullptr);

// 预估一个 Chip 的像素宽度(用于外部自己排版时换行)。
IMGUI_API float ChipWidth(const char* label, bool removable = false);

// Token 输入状态。items 容量建议不超过 64(控件超过 64 项会忽略新输入, 防止无限增长)。
struct ChipItem
{
    char text[64] = {};
};

struct ChipInputState
{
    ImVector<ChipItem> items;
    char edit[128] = {};
};

// Token 输入框: 已选标签流式排列在输入行里, 回车或逗号把当前文本收进 items(可一次粘贴多个),
// 输入为空时按 Backspace 删除最后一个标签, 点标签上的 X 也可删除。
// 返回 true 表示 items 发生了变化。label 画在输入框上方(与其它 Fluent 输入控件一致)。
IMGUI_API bool ChipInput(const char* label, ChipInputState* state, const char* hint = nullptr);

} // namespace Fluent
#endif
