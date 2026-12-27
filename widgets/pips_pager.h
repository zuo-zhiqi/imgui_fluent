// widgets/pips_pager.h - WinUI PipsPager(圆点分页 / 轮播指示器)
#ifndef IM_FLUENT_WIDGET_PIPS_PAGER_H
#define IM_FLUENT_WIDGET_PIPS_PAGER_H

namespace Fluent {

// 圆点分页器。index 取值 0..count-1; count 超过 max_visible 时只显示当前附近的一段并出现
// 前后箭头(点击/方向键翻页)。vertical=true 时纵向排列。
// 点击圆点或获得焦点后按方向键 / Home / End 切换。返回 true 表示 index 发生变化。
IMGUI_API bool PipsPager(const char* id, int* index, int count, bool vertical = false, int max_visible = 5);

} // namespace Fluent
#endif
