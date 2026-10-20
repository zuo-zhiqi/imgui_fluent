// widgets/plot.h - WinUI 风格图表(ImGui Plot* 的 Fluent 封装)
#ifndef IM_FLUENT_WIDGET_PLOT_H
#define IM_FLUENT_WIDGET_PLOT_H
namespace Fluent {
IMGUI_API void PlotLines(const char* label, const float* values, int values_count, int values_offset = 0,
                         const char* overlay_text = NULL, float scale_min = FLT_MAX, float scale_max = FLT_MAX,
                         ImVec2 graph_size = ImVec2(0.0f, 0.0f));
IMGUI_API void PlotHistogram(const char* label, const float* values, int values_count, int values_offset = 0,
                             const char* overlay_text = NULL, float scale_min = FLT_MAX, float scale_max = FLT_MAX,
                             ImVec2 graph_size = ImVec2(0.0f, 0.0f));
} // namespace Fluent
#endif
