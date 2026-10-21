// widgets/calendar_picker.cpp - 日期选择框: 输入框 + 月历弹层
#include "im_fluent_internal.h"
#include <time.h>

namespace Fluent {
using namespace Detail;

namespace {

const char* kWeekdays[7] = { "一", "二", "三", "四", "五", "六", "日" };

bool IsLeapYear(int y) { return (y % 4 == 0 && y % 100 != 0) || y % 400 == 0; }

int DaysInMonth(int y, int m)
{
    static const int kDays[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    return (m == 2 && IsLeapYear(y)) ? 29 : kDays[m - 1];
}

// 0 = 周日
int DayOfWeek(int y, int m, int d)
{
    static const int kTable[12] = { 0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4 };
    if (m < 3)
        y -= 1;
    return (y + y / 4 - y / 100 + y / 400 + kTable[m - 1] + d) % 7;
}

void Today(int* y, int* m, int* d)
{
    const time_t t = time(nullptr);
    const struct tm* lt = localtime(&t);
    if (lt != nullptr)
    {
        *y = lt->tm_year + 1900;
        *m = lt->tm_mon + 1;
        *d = lt->tm_mday;
    }
    else
    {
        *y = 1970; *m = 1; *d = 1;
    }
}

void DrawGlyph(const ImRect& r, ImWchar glyph, ImU32 col)
{
    char text[5] = {};
    EncodeUtf8(glyph, text);
    if (g_icon_font)
        ImGui::PushFont(g_icon_font, ImGui::GetStyle().FontSizeBase * 0.78f);
    const ImVec2 sz = ImGui::CalcTextSize(text);
    ImGui::PushStyleColor(ImGuiCol_Text, ImGui::ColorConvertU32ToFloat4(col));
    ImGui::RenderText(ImVec2(ImFloor(r.GetCenter().x - sz.x * 0.5f),
                             ImFloor(r.GetCenter().y - sz.y * 0.5f)), text);
    ImGui::PopStyleColor();
    if (g_icon_font)
        ImGui::PopFont();
}

bool NavButton(const char* id, const ImRect& r, ImWchar glyph)
{
    ImGui::SetCursorScreenPos(r.Min);
    ImGui::InvisibleButton(id, r.GetSize(), ImGuiButtonFlags_EnableNav);
    const bool clicked = ImGui::IsItemClicked();
    const ImGuiID key = ImGui::GetID(id);
    const float ah = EaseAnim(Mix2(key, 1), ImGui::IsItemHovered() ? 1.0f : 0.0f);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    dl->AddRectFilled(r.Min, r.Max,
        U32(Mix(ImVec4(0, 0, 0, 0), g_palette.SubtleHover, ah)), Sc(g_metrics.CornerRadius));
    DrawGlyph(r, glyph, U32(Mix(g_palette.TextSecondary, g_palette.TextPrimary, ah)));
    DrawFocusRing(r, Sc(g_metrics.CornerRadius));
    return clicked;
}

bool DayCell(int y, int m, int d, bool selected, int today_y, int today_m, int today_d)
{
    const float cell = Sc(32.0f);
    const ImVec2 p = ImGui::GetCursorScreenPos();
    const ImRect r(p, p + ImVec2(cell, cell));

    ImGui::PushID(d);
    ImGui::InvisibleButton("##day", r.GetSize(), ImGuiButtonFlags_EnableNav);
    const bool clicked = ImGui::IsItemClicked();
    const bool hovered = ImGui::IsItemHovered();
    const ImGuiID id = ImGui::GetID("##day");
    ImGui::PopID();

    const float ah = EaseAnim(Mix2(id, 1), hovered ? 1.0f : 0.0f);
    const float rounding = Sc(g_metrics.CornerRadius);
    ImDrawList* dl = ImGui::GetWindowDrawList();

    if (selected)
        dl->AddRectFilled(r.Min + ImVec2(Sc(3.0f), Sc(3.0f)), r.Max - ImVec2(Sc(3.0f), Sc(3.0f)),
                          U32(g_palette.Accent), rounding);
    else
        dl->AddRectFilled(r.Min + ImVec2(Sc(3.0f), Sc(3.0f)), r.Max - ImVec2(Sc(3.0f), Sc(3.0f)),
                          U32(Mix(ImVec4(0, 0, 0, 0), g_palette.SubtleHover, ah)), rounding);

    const bool is_today = (today_y == y && today_m == m && today_d == d);
    if (is_today && !selected)
        dl->AddRect(r.Min + ImVec2(Sc(3.5f), Sc(3.5f)), r.Max - ImVec2(Sc(3.5f), Sc(3.5f)),
                    U32(g_palette.Accent), rounding, 0, ImMax(1.0f, Sc(1.5f)));

    char text[8];
    ImFormatString(text, IM_COUNTOF(text), "%d", d);
    const ImVec2 sz = ImGui::CalcTextSize(text);
    const ImU32 col = U32(selected ? g_palette.TextOnAccent
                                   : Mix(g_palette.TextSecondary, g_palette.TextPrimary, ImMax(ah, 0.35f)));
    dl->AddText(ImVec2(ImFloor(r.GetCenter().x - sz.x * 0.5f),
                       ImFloor(r.GetCenter().y - sz.y * 0.5f)), col, text);

    if (ImGui::IsItemFocused())
        DrawFocusRing(r, rounding);
    return clicked;
}

} // namespace

bool CalendarPicker(const char* label, int* year, int* month, int* day)
{
    PreLabel(label);
    if (year == nullptr || month == nullptr || day == nullptr)
        return false;

    int sel_y = *year, sel_m = *month, sel_d = *day;
    sel_y = ImMax(sel_y, 1);
    sel_m = ImClamp(sel_m, 1, 12);
    sel_d = ImClamp(sel_d, 1, DaysInMonth(sel_y, sel_m));

    char id_buf[256];
    HiddenId(id_buf, IM_COUNTOF(id_buf), "fluent_calendar", label);

    ImGui::PushID(id_buf);
    const float h = Sc(g_metrics.ControlHeight);
    const float w = ImMax(ImGui::CalcItemWidth(), Sc(140.0f));
    ImGui::InvisibleButton("##field", ImVec2(w, h), ImGuiButtonFlags_EnableNav);
    const ImGuiID field_id = ImGui::GetID("##field");
    const ImGuiID popup_id = ImGui::GetID("##cal_popup");
    const bool hovered = ImGui::IsItemHovered();
    const bool focused = ImGui::IsItemFocused();

    ImGuiStorage* st = ImGui::GetStateStorage();
    ImGuiID view_y_key = ImGui::GetID("##cal_view_y");
    ImGuiID view_m_key = ImGui::GetID("##cal_view_m");

    const bool open_requested = ImGui::IsItemClicked() ||
        (focused && (ImGui::IsKeyPressed(ImGuiKey_Enter) || ImGui::IsKeyPressed(ImGuiKey_Space)));
    if (open_requested)
    {
        st->SetInt(view_y_key, sel_y);
        st->SetInt(view_m_key, sel_m);
        ImGui::OpenPopup(popup_id);
    }

    const float ah = EaseAnim(Mix2(field_id, 1), hovered ? 1.0f : 0.0f);
    const ImRect r(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
    const float rounding = Sc(g_metrics.CornerRadius);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    dl->AddRectFilled(r.Min, r.Max, U32(Mix(g_palette.ControlFill, g_palette.ControlFillHover, ah)), rounding);

    char text[32];
    ImFormatString(text, IM_COUNTOF(text), "%04d-%02d-%02d", sel_y, sel_m, sel_d);
    const ImVec2 tsz = ImGui::CalcTextSize(text);
    const float pad_x = ImGui::GetStyle().FramePadding.x + Sc(4.0f);
    ImGui::PushStyleColor(ImGuiCol_Text, g_palette.TextPrimary);
    ImGui::RenderText(ImVec2(r.Min.x + pad_x, r.GetCenter().y - tsz.y * 0.5f), text);
    ImGui::PopStyleColor();

    const ImRect icon_r(ImVec2(r.Max.x - h, r.Min.y), r.Max);
    DrawGlyph(icon_r, Icon::Calendar, U32(Mix(g_palette.TextSecondary, g_palette.TextPrimary, ah)));

    const bool active = ImGui::IsPopupOpen("##cal_popup", ImGuiPopupFlags_None);
    const ImVec4 border = active ? g_palette.Accent : Mix(g_palette.ControlBorder, g_palette.TextTertiary, ah);
    const float bt = ImMax(1.0f, Sc(active ? 2.0f : 1.0f));
    dl->AddRect(r.Min + ImVec2(bt * 0.5f, bt * 0.5f), r.Max - ImVec2(bt * 0.5f, bt * 0.5f),
                U32(border), rounding, 0, bt);
    DrawBottomBorder(dl, r, rounding, U32(g_palette.ControlBorderBottom));
    if (focused)
        DrawFocusRing(r, rounding);

    bool picked = false;
    const float cell = Sc(32.0f);
    const float pad = Sc(8.0f);
    ImGui::SetNextWindowPos(ImVec2(r.Min.x, r.Max.y + Sc(2.0f)), ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(cell * 7.0f + pad * 2.0f, cell * 8.0f + pad * 2.0f), ImGuiCond_Always);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(pad, pad));
    ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding, Sc(g_metrics.OverlayCornerRadius));
    ImGui::PushStyleVar(ImGuiStyleVar_PopupBorderSize, ImMax(1.0f, Sc(1.0f)));
    ImGui::PushStyleColor(ImGuiCol_PopupBg, g_palette.CardBackground);
    ImGui::PushStyleColor(ImGuiCol_Border, g_palette.CardBorder);
    if (ImGui::BeginPopupEx(popup_id, ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoFocusOnAppearing))
    {
        int view_y = st->GetInt(view_y_key, sel_y);
        int view_m = st->GetInt(view_m_key, sel_m);
        const ImVec2 origin = ImGui::GetCursorScreenPos();
        const float grid_w = cell * 7.0f;

        if (NavButton("##prev_month", ImRect(origin, origin + ImVec2(cell, cell)), Icon::ChevronLeft))
        {
            view_m--;
            if (view_m < 1) { view_m = 12; view_y--; }
        }
        if (NavButton("##next_month", ImRect(ImVec2(origin.x + grid_w - cell, origin.y),
                                             ImVec2(origin.x + grid_w, origin.y + cell)), Icon::ChevronRight))
        {
            view_m++;
            if (view_m > 12) { view_m = 1; view_y++; }
        }
        st->SetInt(view_y_key, view_y);
        st->SetInt(view_m_key, view_m);

        ImDrawList* pdl = ImGui::GetWindowDrawList();
        char header[32];
        ImFormatString(header, IM_COUNTOF(header), "%d 年 %d 月", view_y, view_m);
        ImFont* semibold = g_font_semibold ? g_font_semibold : ImGui::GetFont();
        const float base = ImGui::GetStyle().FontSizeBase;
        ImGui::PushFont(semibold, base);
        const ImVec2 hsz = ImGui::CalcTextSize(header);
        pdl->AddText(ImVec2(ImFloor(origin.x + grid_w * 0.5f - hsz.x * 0.5f),
                            ImFloor(origin.y + cell * 0.5f - hsz.y * 0.5f)),
                     U32(g_palette.TextPrimary), header);
        ImGui::PopFont();

        const float week_y = origin.y + cell;
        for (int i = 0; i < 7; i++)
        {
            const ImVec2 wsz = ImGui::CalcTextSize(kWeekdays[i]);
            pdl->AddText(ImVec2(ImFloor(origin.x + i * cell + cell * 0.5f - wsz.x * 0.5f),
                                ImFloor(week_y + cell * 0.5f - wsz.y * 0.5f)),
                         U32(g_palette.TextTertiary), kWeekdays[i]);
        }

        int today_y, today_m, today_d;
        Today(&today_y, &today_m, &today_d);
        const int first_col = (DayOfWeek(view_y, view_m, 1) + 6) % 7; // 周一 = 0
        const int days = DaysInMonth(view_y, view_m);
        const float grid_y = week_y + cell;
        for (int d = 1; d <= days; d++)
        {
            const int idx = first_col + d - 1;
            const int col = idx % 7;
            const int row = idx / 7;
            ImGui::SetCursorScreenPos(ImVec2(origin.x + col * cell, grid_y + row * cell));
            const bool selected = (view_y == sel_y && view_m == sel_m && d == sel_d);
            if (DayCell(view_y, view_m, d, selected, today_y, today_m, today_d))
            {
                *year = view_y;
                *month = view_m;
                *day = d;
                picked = true;
                ImGui::CloseCurrentPopup();
            }
        }
        ImGui::EndPopup();
    }
    ImGui::PopStyleColor(2);
    ImGui::PopStyleVar(3);
    ImGui::PopID();
    return picked;
}

} // namespace Fluent
