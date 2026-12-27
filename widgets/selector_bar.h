// widgets/selector_bar.h - 分段选择器(WinUI SelectorBar 观感)
#ifndef IM_FLUENT_WIDGET_SELECTOR_BAR_H
#define IM_FLUENT_WIDGET_SELECTOR_BAR_H

namespace Fluent {

// 紧凑的分段单选条(2~N 段): 选中项带滑动指示块。stretch=true 时占满可用宽度。
// 返回 true 表示本帧选中项发生变化; 左右方向键在获得焦点后也能切换。
IMGUI_API bool SelectorBar(const char* id, const char* const* items, int count, int* selected,
                           bool stretch = false);

} // namespace Fluent
#endif
