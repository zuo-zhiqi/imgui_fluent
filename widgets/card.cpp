// widgets/card.cpp - Card 容器实现
#include "im_fluent_internal.h"

namespace Fluent {
using namespace Detail;

bool BeginCard(const char* str_id)
{
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(Sc(16.0f), Sc(12.0f)));
    ImGui::PushStyleColor(ImGuiCol_ChildBg, g_palette.CardBackground);
    ImGui::PushStyleColor(ImGuiCol_Border, g_palette.CardBorder);
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, Sc(g_metrics.OverlayCornerRadius));
    ImGui::PushStyleVar(ImGuiStyleVar_ChildBorderSize, ImMax(1.0f, Sc(1.0f)));
    return ImGui::BeginChild(str_id, ImVec2(0.0f, 0.0f), ImGuiChildFlags_AutoResizeY | ImGuiChildFlags_Borders);
}

void EndCard()
{
    ImGui::EndChild();
    ImGui::PopStyleVar(3);
    ImGui::PopStyleColor(2);
}

} // namespace Fluent
