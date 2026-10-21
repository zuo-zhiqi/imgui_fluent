// widgets/smooth_scroll.h - 滚轮平滑滚动
#ifndef IM_FLUENT_WIDGET_SMOOTH_SCROLL_H
#define IM_FLUENT_WIDGET_SMOOTH_SCROLL_H
namespace Fluent {
// 原生 ImGui 收到一格滚轮就把偏移直接挪 5 行(约 80px), 高刷新率下看着像跳帧。
// 本函数把滚轮累加到目标偏移, 当前偏移每帧向目标指数逼近, 约 150ms 走完一格。
//
// 窗口 flags 必须带 ImGuiWindowFlags_NoScrollWithMouse 挡住原生滚轮, 然后在
// Begin/BeginChild 之后、内容之前调用:
//   ImGui::BeginChild("content", size, 0, ImGuiWindowFlags_NoScrollWithMouse);
//   Fluent::SmoothScrollY();
//   ... 内容 ...
//   ImGui::EndChild();
//
// 嵌套滚动区各自调用即可, 滚轮只交给鼠标下最内层的可滚动窗口。拖动滚动条、
// 键盘翻页和程序调用的 SetScrollY 仍由 ImGui 原生处理, 并会中止进行中的动画。
// 只接管纵向滚轮: NoScrollWithMouse 会连同横向滚轮一起关掉, 需要横向滚动就别用。
// rate 是逼近速率(越大越快), 默认 20 表示约 150ms 走完 95%。
IMGUI_API void SmoothScrollY(float rate = 20.0f);
} // namespace Fluent
#endif
