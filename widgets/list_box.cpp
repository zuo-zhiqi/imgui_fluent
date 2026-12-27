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
    if (sz.y == 0.0f)
    {
        // ImGui 默认高度按 7.25 行纯文本估算, 而 Fluent Selectable 行高是 34 逻辑像素,
        // 结果 5 个条目就会溢出、被迫出现滚动条。这里按 Fluent 行高给 5 行空间,
        // 超过 5 行才滚动; 滚动条本身由 ImGui 从内容宽度里预留。
        const float row_h = ImMax(Sc(34.0f), ImGui::GetTextLineHeight() + Sc(12.0f));
        sz.y = row_h * 5.0f + Sc(2.0f) * 4.0f + Sc(4.0f) * 2.0f + Sc(1.0f); // +1 逻辑像素吃掉取整误差
    }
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
