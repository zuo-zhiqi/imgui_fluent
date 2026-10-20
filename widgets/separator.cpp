// widgets/separator.cpp - Separator 实现
#include "im_fluent_internal.h"

namespace Fluent {
using namespace Detail;

void Separator()
{
    ImGui::Dummy(ImVec2(-1.0f, Sc(12.0f)));
    const ImVec2 p = ImGui::GetItemRectMin(), m = ImGui::GetItemRectMax();
    const float y = (p.y + m.y) * 0.5f;
    ImGui::GetWindowDrawList()->AddLine(ImVec2(p.x, y), ImVec2(m.x, y), U32(g_palette.Divider), ImMax(1.0f, Sc(1.0f)));
}

} // namespace Fluent
