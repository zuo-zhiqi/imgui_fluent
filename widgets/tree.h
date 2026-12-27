// widgets/tree.h - WinUI 风格树形控件 / Expander
#ifndef IM_FLUENT_WIDGET_TREE_H
#define IM_FLUENT_WIDGET_TREE_H
namespace Fluent {
// 返回 true 表示处于展开状态(此时子内容需以 TreePop() 结束)。展开状态记在内部存储。
IMGUI_API bool TreeNode(const char* label);                          // 默认折叠
IMGUI_API bool TreeNodeEx(const char* label, bool default_open);     // 指定默认展开状态
IMGUI_API void TreePop();
IMGUI_API bool CollapsingHeader(const char* label, bool default_open = false); // Expander: 不缩进子内容, 无需 TreePop

// 三态复选框状态(由调用方根据子节点汇总后传入; 点击循环 Off->On->Off, Mixed 点击变 On)。
enum class TriState { Off, Mixed, On };

// 带复选框的树节点: 点击行展开/折叠(返回 true 时需 TreePop), 点击复选框翻转 *checked 并把
// *changed 置 true(此时返回当前展开状态, 不切换)。changed 可为 nullptr。
IMGUI_API bool TreeNodeCheck(const char* label, bool* checked, bool default_open = false, bool* changed = nullptr);
// 三态复选框树节点, 语义同上。
IMGUI_API bool TreeNodeTriState(const char* label, TriState* state, bool default_open = false, bool* changed = nullptr);

// 在最近绘制的树节点行右侧叠放一个图标操作按钮(如重命名/删除)。必须在 TreeNode* 调用之后、
// 画其它 item 之前调用。返回 true 表示按钮被点击。selected 为 true 时按钮用强调色底。
IMGUI_API bool TreeNodeAction(const char* id, ImWchar glyph, const char* tooltip = nullptr, bool selected = false);

// 拖拽重排辅助: 紧跟在 TreeNode* 之后调用。
// TreeNodeBeginDragSource: 开始拖动该节点时返回 true(payload 由调用方定义, 常为节点索引)。
// TreeNodeAcceptDrop: 拖动在本节点上松手时返回 true, 并把载荷写入 *payload。
IMGUI_API bool TreeNodeBeginDragSource(int payload);
IMGUI_API bool TreeNodeAcceptDrop(int* payload);

} // namespace Fluent
#endif
