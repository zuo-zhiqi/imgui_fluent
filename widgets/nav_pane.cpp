// widgets/nav_pane.cpp - NavigationView 左侧导航栏实现
#include "im_fluent_internal.h"

namespace Fluent {
using namespace Detail;

static const ImWchar kGlyphNavToggle = Icon::GlobalNavButton;
static const float   kNavRowH = 36.0f;
static const float   kCompactW = 40.0f; // 紧凑模式(仅图标)宽度
static const float   kIconPadL = 12.0f; // 展开模式图标左边距

// BeginNavigationView 每帧写入，供 NavPaneTitle / NavItem 判断紧凑模式
static bool s_nav_compact = false;
static bool s_nav_show_text = false; // 展开到位后才画文字，避免过渡中被裁成半个字

void BeginNavigationView(const char* id, float expanded_width)
{
    ImGuiStorage* outer_st = ImGui::GetStateStorage();
    const ImGuiID base = ImGui::GetID(id);
    const ImGuiID key_compact = Mix2(base, 1);
    const ImGuiID key_width   = Mix2(base, 2);

    bool compact = outer_st->GetBool(key_compact, false) != 0;
    const float exp_w = ImMax(Sc(56.0f), Sc(expanded_width));
    const float target_w = compact ? Sc(kCompactW) : exp_w;
    const float w = EaseAnim(key_width, target_w);
    s_nav_compact = compact;
    s_nav_show_text = !compact && (target_w - w < 1.0f);

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(Sc(4.0f), Sc(4.0f)));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0.0f, Sc(1.0f)));
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, Sc(g_metrics.OverlayCornerRadius));
    ImGui::PushStyleVar(ImGuiStyleVar_ChildBorderSize, ImMax(1.0f, Sc(1.0f)));
    ImGui::PushStyleColor(ImGuiCol_ChildBg, g_palette.CardBackground);
    ImGui::PushStyleColor(ImGuiCol_Border, g_palette.CardBorder);
    // BeginChild 返回 false 只表示内容可跳过, EndChild 仍必须调用, 因此不在此处提前弹栈
    ImGui::BeginChild(id, ImVec2(w, 0.0f), ImGuiChildFlags_Borders,
                      ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoScrollWithMouse);
    SmoothScrollY();

    const float row_h = Sc(32.0f);
    if (ImGui::InvisibleButton("##fluent_nav_toggle", ImVec2(ImGui::GetContentRegionAvail().x, row_h), ImGuiButtonFlags_EnableNav))
    {
        compact = !compact;
        outer_st->SetBool(key_compact, compact);
    }

    const ImRect r(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
    const float rounding = Sc(g_metrics.CornerRadius);
    const float ah = EaseAnim(Mix2(base, 3), (ImGui::IsItemHovered() && !ImGui::IsItemActive()) ? 1.0f : 0.0f);
    ImGui::GetWindowDrawList()->AddRectFilled(r.Min, r.Max, U32(Mix(ImVec4(0, 0, 0, 0), g_palette.SubtleHover, ah)), rounding);
    {
        const float toggle_sz = ImGui::GetStyle().FontSizeBase * 1.15f;
        ImRect ir;
        if (compact)
        {
            const float side = ImMax(Sc(18.0f), toggle_sz);
            ir = ImRect(ImVec2(r.GetCenter().x - side * 0.5f, r.GetCenter().y - side * 0.5f),
                        ImVec2(r.GetCenter().x + side * 0.5f, r.GetCenter().y + side * 0.5f));
        }
        else
        {
            ir = ImRect(ImVec2(r.Min.x + Sc(kIconPadL), r.Min.y),
                        ImVec2(r.Min.x + Sc(kIconPadL) + Sc(24.0f), r.Max.y));
        }
        DrawIconGlyph(ir, kGlyphNavToggle, U32(g_palette.TextSecondary), toggle_sz);
    }
    ImGui::Spacing();
}

void EndNavigationView()
{
    ImGui::EndChild();
    ImGui::PopStyleVar(4);
    ImGui::PopStyleColor(2);
}

void NavPaneTitle(const char* title)
{
    if (!s_nav_show_text || title == NULL || title[0] == '\0')
        return;
    const ImVec2 pos = ImGui::GetCursorScreenPos();
    ImGui::Dummy(ImVec2(ImGui::GetContentRegionAvail().x, ImGui::GetTextLineHeight() + Sc(6.0f)));
    PushText(TextVariant::BodyStrong);
    ImGui::PushStyleColor(ImGuiCol_Text, g_palette.TextPrimary);
    ImGui::RenderText(ImVec2(pos.x + Sc(12.0f), pos.y + Sc(4.0f)), title, nullptr, true);
    ImGui::PopStyleColor();
    PopText();
}

bool NavItem(const char* label, ImWchar glyph, bool selected)
{
    const float h = Sc(kNavRowH);
    char id_buf[256];
    HiddenId(id_buf, IM_COUNTOF(id_buf), "fluent_nav", label);
    const bool clicked = ImGui::InvisibleButton(id_buf, ImVec2(ImGui::GetContentRegionAvail().x, h), ImGuiButtonFlags_EnableNav);
    const ImGuiID id = ImGui::GetID(id_buf);
    const float ah = EaseAnim(Mix2(id, 1), (ImGui::IsItemHovered() && !ImGui::IsItemActive()) ? 1.0f : 0.0f);
    const float ap = EaseAnim(Mix2(id, 2), ImGui::IsItemActive() ? 1.0f : 0.0f);
    const float as = EaseAnim(Mix2(id, 3), selected ? 1.0f : 0.0f);

    const ImRect r(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
    const float rounding = Sc(g_metrics.CornerRadius);
    ImDrawList* dl = ImGui::GetWindowDrawList();

    const ImVec4 base = Mix(Mix(ImVec4(0, 0, 0, 0), g_palette.SubtleHover, ah), g_palette.SubtlePressed, ap);
    dl->AddRectFilled(r.Min, r.Max, U32(Mix(base, g_palette.SelectionFill, as)), rounding);
    if (as > 0.01f)
    {
        const float bar_h = ImMax(Sc(14.0f), h * 0.42f) * as;
        const float bar_w = ImMax(2.0f, Sc(3.0f));
        const ImVec2 b0(r.Min.x + Sc(1.0f), r.GetCenter().y - bar_h * 0.5f);
        dl->AddRectFilled(b0, ImVec2(b0.x + bar_w, b0.y + bar_h), U32(WithAlpha(g_palette.Accent, as)), bar_w * 0.5f);
    }

    const ImVec4 text_col = Mix(g_palette.TextSecondary, g_palette.TextPrimary, ImMax(as, ah));
    if (glyph != 0)
    {
        const float icon_sz = ImGui::GetStyle().FontSizeBase * 1.25f;
        ImRect ir;
        if (s_nav_compact)
        {
            const float side = ImMax(Sc(20.0f), icon_sz);
            ir = ImRect(ImVec2(r.GetCenter().x - side * 0.5f, r.GetCenter().y - side * 0.5f),
                        ImVec2(r.GetCenter().x + side * 0.5f, r.GetCenter().y + side * 0.5f));
        }
        else
        {
            ir = ImRect(ImVec2(r.Min.x + Sc(kIconPadL), r.Min.y),
                        ImVec2(r.Min.x + Sc(kIconPadL) + Sc(24.0f), r.Max.y));
        }
        DrawIconGlyph(ir, glyph, U32(text_col), icon_sz);
    }

    // 紧凑模式只显示图标: 标签必须整条不画, 否则会被面板边界裁出半个字
    if (s_nav_show_text)
    {
        PushText(selected ? TextVariant::BodyStrong : TextVariant::Body);
        const ImVec2 tsz = ImGui::CalcTextSize(label, nullptr, true);
        ImGui::PushStyleColor(ImGuiCol_Text, text_col);
        ImGui::RenderText(ImVec2(r.Min.x + (glyph != 0 ? Sc(40.0f) : Sc(16.0f)), r.GetCenter().y - tsz.y * 0.5f), label, nullptr, true);
        ImGui::PopStyleColor();
        PopText();
    }

    return clicked;
}

void NavPaneFooter(int rows)
{
    const float need = ImMax(1, rows) * (Sc(kNavRowH) + Sc(1.0f)) + Sc(8.0f);
    const float y = ImGui::GetWindowHeight() - need;
    if (y > ImGui::GetCursorPosY())
        ImGui::SetCursorPosY(y);
}

} // namespace Fluent
