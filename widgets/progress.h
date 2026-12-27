// widgets/progress.h - WinUI ProgressBar / ProgressRing
#ifndef IM_FLUENT_WIDGET_PROGRESS_H
#define IM_FLUENT_WIDGET_PROGRESS_H
namespace Fluent {
IMGUI_API void ProgressBar(float fraction, const ImVec2& size_arg = ImVec2(-1.0f, 0.0f), const char* label = nullptr);
// 不确定进度条: 一段滑块来回滑动, 需要每帧调用。
IMGUI_API void ProgressBarIndeterminate(const ImVec2& size_arg = ImVec2(-1.0f, 0.0f));
IMGUI_API void ProgressRing(float size = 32.0f); // 不确定进度圆环(需每帧调用)
// 确定进度圆环: fraction 0..1, 左下方起点顺时针填充。
IMGUI_API void ProgressRingValue(float fraction, float size = 32.0f);
} // namespace Fluent
#endif
