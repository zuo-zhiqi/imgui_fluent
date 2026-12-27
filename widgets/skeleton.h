// widgets/skeleton.h - 骨架屏占位(Skeleton / Shimmer)
#ifndef IM_FLUENT_WIDGET_SKELETON_H
#define IM_FLUENT_WIDGET_SKELETON_H

namespace Fluent {

// 骨架屏占位块: 圆角底 + 一条流动高光。width<=0 占满可用宽度, height<=0 用一行文本高度。
// rounding 为逻辑像素。
IMGUI_API void Skeleton(float width = 0.0f, float height = 0.0f, float rounding = 4.0f);

// 多行文本占位: 前 lines-1 行占满宽度, 最后一行约 70%(模拟段落)。
IMGUI_API void SkeletonText(int lines = 3, float line_height = 0.0f, float line_spacing = 0.0f);

} // namespace Fluent
#endif
