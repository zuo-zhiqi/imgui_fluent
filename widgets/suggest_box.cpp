// widgets/suggest_box.cpp - 带建议列表的搜索/输入框实现
#include "im_fluent_internal.h"
#include <string.h>

namespace Fluent {
using namespace Detail;

bool SuggestBox(const char* label, char* buf, size_t buf_size,
                const char* const* items, int count,
                int* selected, const char* hint)
{
    PreLabel(label);
    if (buf == nullptr || buf_size == 0)
        return false;

    char id_buf[256];
    HiddenId(id_buf, IM_COUNTOF(id_buf), "fluent_suggest", label);

    ImGui::SetNextItemWidth(ImGui::CalcItemWidth());
    const float pad_y = ImMax(4.0f, (Sc(g_metrics.ControlHeight) - ImGui::GetFontSize()) * 0.5f);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(ImGui::GetStyle().FramePadding.x, pad_y));
    const bool edited = ImGui::InputTextWithHint(id_buf, hint ? hint : "", buf, buf_size);
    ImGui::PopStyleVar();
    DrawFieldUnderline(ImGui::IsItemFocused());

    const ImVec2 rmin = ImGui::GetItemRectMin();
    const ImVec2 rmax = ImGui::GetItemRectMax();
    const bool active = ImGui::IsItemActive();
    const bool clicked = ImGui::IsItemClicked();
    const bool activated = ImGui::IsItemActivated();

    ImGui::PushID(id_buf);
    const ImGuiID popup_id = ImGui::GetID("##suggest_popup");
    const ImGuiID hover_key = ImGui::GetID("##suggest_hover");
    const ImGuiID suppress_key = ImGui::GetID("##suggest_suppress");
    ImGuiStorage* parent_st = ImGui::GetStateStorage();

    if (edited || clicked || activated)
        parent_st->SetBool(suppress_key, false);
    const bool suppress = parent_st->GetBool(suppress_key, false);

    bool result = false;
    int hover = parent_st->GetInt(hover_key, 0);

    if ((edited || clicked || activated) && active && buf[0] != '\0' && !suppress)
        ImGui::OpenPopup(popup_id);

    ImGui::SetNextWindowPos(ImVec2(rmin.x, rmax.y + Sc(2.0f)));
    ImGui::SetNextWindowSize(ImVec2(rmax.x - rmin.x, 0.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(Sc(4.0f), Sc(4.0f)));
    ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding, Sc(g_metrics.CornerRadius));
    ImGui::PushStyleVar(ImGuiStyleVar_PopupBorderSize, ImMax(1.0f, Sc(1.0f)));
    ImGui::PushStyleColor(ImGuiCol_PopupBg, g_palette.CardBackground);
    ImGui::PushStyleColor(ImGuiCol_Border, g_palette.CardBorder);

    // 同 CalendarPicker: BeginPopupEx 不会自动去掉标题栏/缩放手柄, 必须显式传
    if (ImGui::BeginPopupEx(popup_id, ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoTitleBar |
                            ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoFocusOnAppearing |
                            ImGuiWindowFlags_NoNav))
    {
        const ImRect field_r(rmin, rmax);
        ClosePopupOnOutsideClick(&field_r);
        int matches[16];
        int nmatch = 0;
        for (int i = 0; i < count && nmatch < IM_COUNTOF(matches); i++)
            if (items[i] != nullptr && ImStristr(items[i], nullptr, buf, nullptr) != nullptr)
                matches[nmatch++] = i;

        if (nmatch > 0)
        {
            if (ImGui::IsKeyPressed(ImGuiKey_DownArrow))
                hover = (hover + 1) % nmatch;
            if (ImGui::IsKeyPressed(ImGuiKey_UpArrow))
                hover = (hover + nmatch - 1) % nmatch;
            hover = ImClamp(hover, 0, nmatch - 1);

            if (ImGui::IsKeyPressed(ImGuiKey_Enter) || ImGui::IsKeyPressed(ImGuiKey_KeypadEnter))
            {
                const int pick = matches[hover];
                ImFormatString(buf, buf_size, "%s", items[pick]);
                if (selected)
                    *selected = pick;
                parent_st->SetBool(suppress_key, true);
                result = true;
                ImGui::CloseCurrentPopup();
            }
        }

        if (!result)
        {
            for (int n = 0; n < nmatch; n++)
            {
                ImGui::PushID(matches[n]);
                if (ImGui::Selectable(items[matches[n]], n == hover))
                {
                    const int pick = matches[n];
                    ImFormatString(buf, buf_size, "%s", items[pick]);
                    if (selected)
                        *selected = pick;
                    parent_st->SetBool(suppress_key, true);
                    hover = n;
                    result = true;
                    ImGui::CloseCurrentPopup();
                }
                if (ImGui::IsItemHovered())
                    hover = n;
                ImGui::PopID();
            }
            if (nmatch == 0)
            {
                ImGui::PushStyleColor(ImGuiCol_Text, g_palette.TextTertiary);
                ImGui::TextUnformatted("无匹配项");
                ImGui::PopStyleColor();
            }
        }

        ImGui::EndPopup();
    }

    ImGui::PopStyleColor(2);
    ImGui::PopStyleVar(3);
    parent_st->SetInt(hover_key, hover);
    ImGui::PopID();
    return result;
}

} // namespace Fluent
