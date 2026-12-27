// widgets/command_bar.h - 声明式命令栏(自动溢出菜单)
#ifndef IM_FLUENT_WIDGET_COMMAND_BAR_H
#define IM_FLUENT_WIDGET_COMMAND_BAR_H

namespace Fluent {

struct CommandBarItem
{
    const char* id = nullptr;             // 唯一 id(可空, 此时用数组下标区分)
    const char* label = nullptr;          // 显示文本; show_labels=false 且带图标时作为 tooltip
    ImWchar     glyph = 0;                // 可选图标字形
    bool        secondary = false;        // 次要命令: 永远只出现在溢出菜单里
    bool        enabled = true;
    bool        separator_before = false; // 在本项前画一条分隔线
};

// 一条声明式命令栏: 自动按可用宽度排版, 放不下的命令(以及所有 secondary)收进最右侧的
// "…" 溢出菜单。show_labels=false 时带图标的命令只显示图标(悬停 tooltip 显示 label)。
// 返回本帧被点击命令在 items 中的下标(没点返回 -1); hidden_count 非空时写入溢出菜单条数。
// 按钮在溢出菜单里被点击时同样返回对应下标。
IMGUI_API int CommandBar(const char* id, const CommandBarItem* items, int count,
                         bool show_labels = true, int* hidden_count = nullptr);

} // namespace Fluent
#endif
