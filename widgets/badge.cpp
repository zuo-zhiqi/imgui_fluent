// widgets/badge.cpp - Badge 实现
#include "im_fluent_internal.h"

namespace Fluent {
using namespace Detail;

void Badge(const char* text, const ImVec4& bg)
{
    ImVec4 bg_col = bg;
    if (bg_col.w <= 0.0f)
        bg_col = g_palette.Accent;
    PushText(TextVariant::Caption);
    const ImVec2 tsz = ImGui::CalcTextSize(text);
    const ImVec2 size(tsz.x + Sc(14.0f), ImMax(Sc(18.0f), tsz.y + Sc(4.0f)));
    ImGui::Dummy(size);
    const ImVec2 p = ImGui::GetItemRectMin(), m = ImGui::GetItemRectMax();
    ImDrawList* dl = ImGui::GetWindowDrawList();
    dl->AddRectFilled(p, m, U32(bg_col), (m.y - p.y) * 0.5f);
    const ImVec4 txt_col = Luminance(bg_col) > 0.55f ? ImVec4(0, 0, 0, 0.9f) : ImVec4(1, 1, 1, 0.95f);
    ImGui::PushStyleColor(ImGuiCol_Text, txt_col);
    ImGui::RenderText(ImVec2((p.x + m.x) * 0.5f - tsz.x * 0.5f, (p.y + m.y) * 0.5f - tsz.y * 0.5f), text);
    ImGui::PopStyleColor();
    PopText();
}

} // namespace Fluent
