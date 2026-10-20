// widgets/tooltip.cpp - Tooltip 实现
#include "im_fluent_internal.h"

namespace Fluent {
using namespace Detail;

void Tooltip(const char* text)
{
    if (ImGui::BeginTooltip())
    {
        PushText(TextVariant::Body);
        ImGui::TextUnformatted(text);
        PopText();
        ImGui::EndTooltip();
    }
}

} // namespace Fluent
