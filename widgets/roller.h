// widgets/roller.h - 滚轮选择器(WinUI LoopSelector / RollerPicker 观感)
#ifndef IM_FLUENT_WIDGET_ROLLER_H
#define IM_FLUENT_WIDGET_ROLLER_H

namespace Fluent {

// 中间一行为当前项, 上下露出相邻项。滚轮、拖动、点击相邻行、获得焦点后按
// 上下方向键都能切换, 显示偏移带指数缓动。index 越界会被夹到 [0, count-1]。
// visible_rows 建议取奇数(默认 3), width<=0 时用 CalcItemWidth()。
// 返回 true 表示本帧选中项发生了变化。
IMGUI_API bool Roller(const char* label, const char* const* items, int count, int* index,
                      int visible_rows = 3, float width = 0.0f);

} // namespace Fluent
#endif
