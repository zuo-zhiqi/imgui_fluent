// widgets/rating_control.h - WinUI RatingControl(星级评分)
#ifndef IM_FLUENT_WIDGET_RATING_CONTROL_H
#define IM_FLUENT_WIDGET_RATING_CONTROL_H

namespace Fluent {

// 星级评分。value 会被夹到 [0, max_stars]; allow_half=true 时按 0.5 步进(悬停时左侧半星预览)。
// 点击当前相同的值会清零(IsClearEnabled 行为)。readonly=true 时只显示, 不接收交互。
// 获得焦点后可用左右方向键调整, Home/End 到两端。返回 true 表示值在本次调用被修改。
IMGUI_API bool RatingControl(const char* id, float* value, int max_stars = 5, bool allow_half = false,
                             bool readonly = false);
IMGUI_API bool RatingControl(const char* id, int* value, int max_stars = 5, bool readonly = false);

} // namespace Fluent
#endif
