// widgets/progress.h - WinUI ProgressBar / ProgressRing
#ifndef IM_FLUENT_WIDGET_PROGRESS_H
#define IM_FLUENT_WIDGET_PROGRESS_H
namespace Fluent {
IMGUI_API void ProgressBar(float fraction, const ImVec2& size_arg = ImVec2(-1.0f, 0.0f), const char* label = nullptr);
IMGUI_API void ProgressRing(float size = 32.0f); // 不确定进度圆环(需每帧调用)
} // namespace Fluent
#endif
