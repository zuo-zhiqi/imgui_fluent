// widgets/flow_layout.h - 流式布局辅助(放不下自动换行)
#ifndef IM_FLUENT_WIDGET_FLOW_LAYOUT_H
#define IM_FLUENT_WIDGET_FLOW_LAYOUT_H
namespace Fluent {

// 在画完一个 item 之后调用。下一个宽度为 next_width 的 item 如果还能放进当前行,
// 就与上一个 item 同行(间距 spacing); 否则保持在新行。
//
// 即时模式没有"先量全部子项再排版"的阶段, 所以和 Qt 的 FlowLayout 不同:
// 换行判断需要调用方把下一个控件的预估宽度传进来(按钮可用
// CalcTextSize(label).x + 2 * ButtonPadX)。返回 true 表示选择了同行。
IMGUI_API bool FlowLayoutNext(float next_width, float spacing = 8.0f);

} // namespace Fluent
#endif
