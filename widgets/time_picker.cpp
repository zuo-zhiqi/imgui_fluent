// widgets/time_picker.cpp - 时间选择器实现
#include "im_fluent_internal.h"

namespace Fluent {
using namespace Detail;

namespace {

struct TimeItems
{
    char hour_text[24][4];
    char min_text[60][4];
    char sec_text[60][4];
    const char* hours[24];
    const char* mins[60];
    const char* secs[60];
};

const TimeItems& GetTimeItems()
{
    static TimeItems items;
    static bool init = false;
    if (!init)
    {
        for (int i = 0; i < 24; ++i)
        {
            ImFormatString(items.hour_text[i], IM_COUNTOF(items.hour_text[i]), "%02d", i);
            items.hours[i] = items.hour_text[i];
        }
        for (int i = 0; i < 60; ++i)
        {
            ImFormatString(items.min_text[i], IM_COUNTOF(items.min_text[i]), "%02d", i);
            ImFormatString(items.sec_text[i], IM_COUNTOF(items.sec_text[i]), "%02d", i);
            items.mins[i] = items.min_text[i];
            items.secs[i] = items.sec_text[i];
        }
        init = true;
    }
    return items;
}

} // namespace

bool TimePicker(const char* label, int* hour, int* minute, int* second)
{
    PreLabel(label);
    if (hour == nullptr || minute == nullptr)
        return false;

    *hour = ImClamp(*hour, 0, 23);
    *minute = ImClamp(*minute, 0, 59);
    if (second != nullptr)
        *second = ImClamp(*second, 0, 59);

    char id_buf[256];
    HiddenId(id_buf, IM_COUNTOF(id_buf), "fluent_time", label);
    ImGui::PushID(id_buf);

    const float h = Sc(g_metrics.ControlHeight);
    const float w = ImMax(ImGui::CalcItemWidth(), Sc(160.0f));
    const bool field_pressed = ImGui::InvisibleButton("##field", ImVec2(w, h), ImGuiButtonFlags_EnableNav);
    const ImGuiID field_id = ImGui::GetID("##field");
    const ImGuiID popup_id = ImGui::GetID("##time_popup");
    const bool hovered = ImGui::IsItemHovered();
    if (field_pressed)
        ImGui::OpenPopup(popup_id);

    const float ah = EaseAnim(Mix2(field_id, 1), hovered ? 1.0f : 0.0f);
    const ImRect r(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
    const float rounding = Sc(g_metrics.CornerRadius);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    dl->AddRectFilled(r.Min, r.Max, U32(Mix(g_palette.ControlFill, g_palette.ControlFillHover, ah)), rounding);

    char text[32];
    if (second != nullptr)
        ImFormatString(text, IM_COUNTOF(text), "%02d:%02d:%02d", *hour, *minute, *second);
    else
        ImFormatString(text, IM_COUNTOF(text), "%02d:%02d", *hour, *minute);
    const ImVec2 tsz = ImGui::CalcTextSize(text);
    const float pad_x = ImGui::GetStyle().FramePadding.x + Sc(4.0f);
    dl->AddText(ImVec2(r.Min.x + pad_x, r.GetCenter().y - tsz.y * 0.5f), U32(g_palette.TextPrimary), text);

    const ImRect icon_r(ImVec2(r.Max.x - h, r.Min.y), r.Max);
    DrawIconGlyph(icon_r, Icon::Clock, U32(Mix(g_palette.TextSecondary, g_palette.TextPrimary, ah)),
                  ImGui::GetStyle().FontSizeBase * 0.85f);

    const bool active = ImGui::IsPopupOpen("##time_popup", ImGuiPopupFlags_None);
    const ImVec4 border = active ? g_palette.Accent : Mix(g_palette.ControlBorder, g_palette.TextTertiary, ah);
    const float bt = ImMax(1.0f, Sc(active ? 2.0f : 1.0f));
    dl->AddRect(r.Min + ImVec2(bt * 0.5f, bt * 0.5f), r.Max - ImVec2(bt * 0.5f, bt * 0.5f),
                U32(border), rounding, 0, bt);
    DrawBottomBorder(dl, r, rounding, U32(g_palette.ControlBorderBottom));
    if (ImGui::IsItemFocused())
        DrawFocusRingAt(r, rounding);

    bool changed = false;
    const float col_w = Sc(64.0f);
    const float popup_w = col_w * (second != nullptr ? 3.0f : 2.0f) + Sc(28.0f);
    ImGui::SetNextWindowPos(ImVec2(r.Min.x, r.Max.y + Sc(2.0f)), ImGuiCond_Always);
    ImGui::SetNextWindowSizeConstraints(ImVec2(popup_w, 0.0f), ImVec2(popup_w, FLT_MAX));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(Sc(10.0f), Sc(8.0f)));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(Sc(8.0f), Sc(4.0f)));
    ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding, Sc(g_metrics.OverlayCornerRadius));
    ImGui::PushStyleVar(ImGuiStyleVar_PopupBorderSize, ImMax(1.0f, Sc(1.0f)));
    ImGui::PushStyleColor(ImGuiCol_PopupBg, g_palette.CardBackground);
    ImGui::PushStyleColor(ImGuiCol_Border, g_palette.CardBorder);
    if (ImGui::BeginPopupEx(popup_id, ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoFocusOnAppearing |
                                         ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
                                         ImGuiWindowFlags_AlwaysAutoResize))
    {
        ClosePopupOnOutsideClick(&r);
        const TimeItems& items = GetTimeItems();
        int hh = *hour, mm = *minute, ss = second ? *second : 0;
        if (Roller("时", items.hours, 24, &hh, 3, col_w)) { *hour = hh; changed = true; }
        ImGui::SameLine();
        if (Roller("分", items.mins, 60, &mm, 3, col_w)) { *minute = mm; changed = true; }
        if (second != nullptr)
        {
            ImGui::SameLine();
            if (Roller("秒", items.secs, 60, &ss, 3, col_w)) { *second = ss; changed = true; }
        }
        ImGui::EndPopup();
    }
    ImGui::PopStyleColor(2);
    ImGui::PopStyleVar(4);
    ImGui::PopID();
    return changed;
}

} // namespace Fluent
