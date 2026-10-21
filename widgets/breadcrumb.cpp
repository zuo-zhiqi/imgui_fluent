// widgets/breadcrumb.cpp - WinUI 风格面包屑导航实现
#include "im_fluent_internal.h"

namespace Fluent {
using namespace Detail;

namespace {

const ImWchar kChevron = Icon::ChevronRight;

float CrumbPadX() { return Sc(8.0f); }

float CrumbHeight() { return ImMax(Sc(26.0f), ImGui::GetFontSize() + Sc(6.0f)); }

float ChevronWidth() { return Sc(16.0f); }

void DrawChevron(const ImRect& r)
{
    char glyph[5] = {};
    EncodeUtf8(kChevron, glyph);
    if (g_icon_font)
        ImGui::PushFont(g_icon_font, ImGui::GetStyle().FontSizeBase * 0.72f);
    const ImVec2 sz = ImGui::CalcTextSize(glyph);
    ImGui::PushStyleColor(ImGuiCol_Text, g_palette.TextTertiary);
    ImGui::RenderText(ImVec2(r.GetCenter().x - sz.x * 0.5f, r.GetCenter().y - sz.y * 0.5f), glyph);
    ImGui::PopStyleColor();
    if (g_icon_font)
        ImGui::PopFont();
}

bool CrumbButton(const char* text, int slot, bool current, float width)
{
    ImGui::PushID(slot);
    ImGui::InvisibleButton("##crumb", ImVec2(width, CrumbHeight()), ImGuiButtonFlags_EnableNav);
    const bool clicked = ImGui::IsItemClicked(ImGuiMouseButton_Left);
    const ImGuiID id = ImGui::GetID("##crumb");
    const float ah = EaseAnim(Mix2(id, 1), ImGui::IsItemHovered() ? 1.0f : 0.0f);
    const float ap = EaseAnim(Mix2(id, 2), ImGui::IsItemActive() ? 1.0f : 0.0f);

    const ImRect r(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const float rounding = Sc(g_metrics.CornerRadius);
    dl->AddRectFilled(r.Min, r.Max,
        U32(Mix(Mix(ImVec4(0, 0, 0, 0), g_palette.SubtleHover, ah), g_palette.SubtlePressed, ap)), rounding);

    const ImVec2 tsz = ImGui::CalcTextSize(text, nullptr, true);
    ImGui::PushStyleColor(ImGuiCol_Text, current ? g_palette.TextPrimary
                                                 : Mix(g_palette.TextSecondary, g_palette.TextPrimary, ah));
    ImGui::RenderText(ImVec2(r.Min.x + CrumbPadX(), r.GetCenter().y - tsz.y * 0.5f), text, nullptr, true);
    ImGui::PopStyleColor();
    DrawFocusRing(r, rounding);
    ImGui::PopID();
    return clicked;
}

} // namespace

int BreadcrumbBar(const char* str_id, const char* const* items, int count)
{
    if (items == nullptr || count <= 0)
        return -1;

    ImGui::PushID(str_id ? str_id : "fluent_breadcrumb");

    const float chev_w = ChevronWidth();
    const float avail = ImGui::GetContentRegionAvail().x;

    float total = 0.0f;
    for (int i = 0; i < count; i++)
    {
        total += ImGui::CalcTextSize(items[i], nullptr, true).x + CrumbPadX() * 2.0f;
        if (i + 1 < count)
            total += chev_w;
    }

    ImVector<int> slots;
    slots.reserve(count + 1);
    bool collapsed = false;
    if (avail > 0.0f && total > avail && count > 3)
    {
        collapsed = true;
        slots.push_back(0);
        slots.push_back(-1); // 省略号
        slots.push_back(count - 2);
        slots.push_back(count - 1);
    }
    else
    {
        for (int i = 0; i < count; i++)
            slots.push_back(i);
    }

    int result = -1;
    bool more_clicked = false;
    for (int n = 0; n < slots.Size; n++)
    {
        if (n > 0)
        {
            ImGui::SameLine(0.0f, 0.0f);
            ImGui::Dummy(ImVec2(chev_w, CrumbHeight()));
            DrawChevron(ImRect(ImGui::GetItemRectMin(), ImGui::GetItemRectMax()));
            ImGui::SameLine(0.0f, 0.0f);
        }

        const int slot = slots[n];
        if (slot == -1)
        {
            const float w = ImGui::CalcTextSize("…").x + CrumbPadX() * 2.0f;
            if (CrumbButton("…", count + 1, false, w))
                more_clicked = true;
            continue;
        }

        const float w = ImGui::CalcTextSize(items[slot], nullptr, true).x + CrumbPadX() * 2.0f;
        if (CrumbButton(items[slot], slot, slot == count - 1, w))
            result = slot;
    }

    if (more_clicked)
        ImGui::OpenPopup("##crumbs_more");
    if (collapsed && ImGui::BeginPopup("##crumbs_more"))
    {
        for (int i = 1; i < count - 2; i++)
        {
            if (ImGui::Selectable(items[i]))
            {
                result = i;
                ImGui::CloseCurrentPopup();
            }
        }
        ImGui::EndPopup();
    }

    ImGui::PopID();
    return result;
}

} // namespace Fluent
