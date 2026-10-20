// widgets/tree.h - WinUI 风格树形控件 / Expander
#ifndef IM_FLUENT_WIDGET_TREE_H
#define IM_FLUENT_WIDGET_TREE_H
namespace Fluent {
// 返回 true 表示处于展开状态(此时子内容需以 TreePop() 结束)。展开状态记在内部存储。
IMGUI_API bool TreeNode(const char* label);                          // 默认折叠
IMGUI_API bool TreeNodeEx(const char* label, bool default_open);     // 指定默认展开状态
IMGUI_API void TreePop();
IMGUI_API bool CollapsingHeader(const char* label, bool default_open = false); // Expander: 不缩进子内容, 无需 TreePop
} // namespace Fluent
#endif
