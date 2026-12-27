// widgets/splitter.cpp - 可拖动分隔条实现
#include "im_fluent_internal.h"

namespace Fluent {
using namespace Detail;

bool Splitter(const char* id, SplitterAxis axis, float thickness, float* size1, float* size2,
              float min_size1, float min_size2)
{
    if (size1 == nullptr || size2 == nullptr)
        return false;
    if (id == nullptr) id = "##fluent_splitter";
    const float t = ImMax(1.0f, Sc(thickness));
    const ImVec2 avail = ImGui::GetContentRegionAvail();
    const bool vertical = axis == SplitterAxis::Vertical;
    const ImVec2 item_size = vertical ? ImVec2(t, ImMax(avail.y, 1.0f)) : ImVec2(ImMax(avail.x, 1.0f), t);

    ImGui::PushID(id);
    ImGui::Dummy(item_size);
    const ImRect bb(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
    const ImGuiID sid = ImGui::GetID("##bar");
    // SplitterBehavior 自己会按 ImGuiCol_Separator* 把整条矩形填满; 压成透明后用 Fluent 画法覆盖
    ImGui::PushStyleColor(ImGuiCol_Separator, ImVec4(0, 0, 0, 0));
    ImGui::PushStyleColor(ImGuiCol_SeparatorHovered, ImVec4(0, 0, 0, 0));
    ImGui::PushStyleColor(ImGuiCol_SeparatorActive, ImVec4(0, 0, 0, 0));
    const bool held = ImGui::SplitterBehavior(bb, sid, vertical ? ImGuiAxis_X : ImGuiAxis_Y, size1, size2,
                                              min_size1, min_size2, Sc(3.0f), 0.0f, 0);
    const bool hovered = ImGui::IsItemHovered();
    ImGui::PopStyleColor(3);
    ImGui::PopID();

    const float ah = EaseAnim(Mix2(sid, 1), (hovered || held) ? 1.0f : 0.0f);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImVec4 col = Mix(g_palette.Divider, g_palette.TextTertiary, ah);
    if (held)
        col = g_palette.Accent;
    const float lw = ImLerp(ImMax(1.0f, Sc(1.0f)), ImMax(2.0f, Sc(3.0f)), ah);
    if (vertical)
    {
        const float cx = bb.GetCenter().x;
        dl->AddRectFilled(ImVec2(cx - lw * 0.5f, bb.Min.y), ImVec2(cx + lw * 0.5f, bb.Max.y), U32(col), lw * 0.5f);
        // 悬停/拖动时在中心画三个小点作为抓握提示
        if (ah > 0.01f)
        {
            for (int i = -1; i <= 1; ++i)
                dl->AddCircleFilled(ImVec2(cx, bb.GetCenter().y + (float)i * Sc(6.0f)), Sc(1.2f) * ah,
                                    U32(WithAlpha(g_palette.TextOnAccent, ah)));
        }
    }
    else
    {
        const float cy = bb.GetCenter().y;
        dl->AddRectFilled(ImVec2(bb.Min.x, cy - lw * 0.5f), ImVec2(bb.Max.x, cy + lw * 0.5f), U32(col), lw * 0.5f);
        if (ah > 0.01f)
        {
            for (int i = -1; i <= 1; ++i)
                dl->AddCircleFilled(ImVec2(bb.GetCenter().x + (float)i * Sc(6.0f), cy), Sc(1.2f) * ah,
                                    U32(WithAlpha(g_palette.TextOnAccent, ah)));
        }
    }
    return held;
}

} // namespace Fluent
