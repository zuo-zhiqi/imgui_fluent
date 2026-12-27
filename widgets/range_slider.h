// widgets/range_slider.h - 双滑块范围选择(RangeSlider)
#ifndef IM_FLUENT_WIDGET_RANGE_SLIDER_H
#define IM_FLUENT_WIDGET_RANGE_SLIDER_H

namespace Fluent {

// 双滑块范围选择: v_min <= v_max, 两个值都会被夹到 [lo, hi]。
// 头部左侧标签、右侧显示当前区间; 点击/拖动靠近的滑块; 获得焦点后左右方向键移动滑块
// (Shift+方向键移动最大值), Home/End 移到端点。返回 true 表示区间发生变化。
IMGUI_API bool RangeSlider(const char* label, float* v_min, float* v_max, float lo, float hi,
                           const char* fmt = "%.1f");
IMGUI_API bool RangeSliderInt(const char* label, int* v_min, int* v_max, int lo, int hi,
                              const char* fmt = "%d");

} // namespace Fluent
#endif
