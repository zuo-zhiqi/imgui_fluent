// widgets/flow_layout.cpp - 流式布局辅助实现
#include "im_fluent_internal.h"

namespace Fluent {

bool FlowLayoutNext(float next_width, float spacing)
{
    ImGuiWindow* window = ImGui::GetCurrentWindow();
    if (window == nullptr)
        return false;

    const ImVec2 last = ImGui::GetItemRectMax();
    const float right = window->InnerRect.Max.x;
    if (last.x + spacing + next_width <= right)
    {
        ImGui::SameLine(0.0f, spacing);
        return true;
    }
    return false;
}

} // namespace Fluent
