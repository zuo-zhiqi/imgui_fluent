// widgets/plot.cpp - Plot* Fluent 封装实现
#include "im_fluent_internal.h"

namespace Fluent {
using namespace Detail;

void PlotLines(const char* label, const float* values, int values_count, int values_offset,
               const char* overlay_text, float scale_min, float scale_max, ImVec2 graph_size)
{
    PreLabel(label);
    char id_buf[256];
    HiddenId(id_buf, IM_COUNTOF(id_buf), "fluent_plotl", label);
    ImGui::PlotLines(id_buf, values, values_count, values_offset, overlay_text, scale_min, scale_max, graph_size);
}

void PlotHistogram(const char* label, const float* values, int values_count, int values_offset,
                   const char* overlay_text, float scale_min, float scale_max, ImVec2 graph_size)
{
    PreLabel(label);
    char id_buf[256];
    HiddenId(id_buf, IM_COUNTOF(id_buf), "fluent_ploth", label);
    ImGui::PlotHistogram(id_buf, values, values_count, values_offset, overlay_text, scale_min, scale_max, graph_size);
}

} // namespace Fluent
