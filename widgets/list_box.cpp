// widgets/list_box.cpp - ListView 风格列表容器实现
#include "im_fluent_internal.h"

namespace Fluent {
using namespace Detail;

bool BeginListBox(const char* label, const ImVec2& size)
{
    PreLabel(label);
    char id_buf[256];
    HiddenId(id_buf, IM_COUNTOF(id_buf), "fluent_list", label);

    ImGui::PushStyleColor(ImGuiCol_FrameBg, g_palette.CardBackground);
    ImGui::PushStyleColor(ImGuiCol_Border, g_palette.CardBorder);
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, Sc(g_metrics.OverlayCornerRadius));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(Sc(4), Sc(2)));
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(Sc(4), Sc(4)));
    ImVec2 sz = size;
    if (sz.x == 0.0f) sz.x = ImGui::CalcItemWidth();
    const bool open = ImGui::BeginListBox(id_buf, sz);
    if (!open)
    {
        // ImGui 约定: BeginListBox 返回 false 时不得调用 EndListBox, 此处自行弹出样式
        ImGui::PopStyleVar(3);
        ImGui::PopStyleColor(2);
    }
    return open;
}

void EndListBox()
{
    ImGui::EndListBox();
    ImGui::PopStyleVar(3);
    ImGui::PopStyleColor(2);
}

} // namespace Fluent
