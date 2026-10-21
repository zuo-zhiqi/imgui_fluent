// widgets/breadcrumb.h - WinUI 风格面包屑导航
#ifndef IM_FLUENT_WIDGET_BREADCRUMB_H
#define IM_FLUENT_WIDGET_BREADCRUMB_H
namespace Fluent {

// 一行可点击的路径层级, 项之间画分隔箭头。返回被点击项的索引, 没点击返回 -1。
// 最后一项按"当前页"加粗; 总宽超过可用宽度且项数 > 3 时, 中间项折叠进省略号菜单。
// str_id 用于区分同一窗口里的多个面包屑; items 里的字符串不需要长期存活(本帧有效即可)。
IMGUI_API int BreadcrumbBar(const char* str_id, const char* const* items, int count);

} // namespace Fluent
#endif
