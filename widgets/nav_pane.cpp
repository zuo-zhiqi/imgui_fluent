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

bool NavItemEx(const char* label, ImWchar glyph, bool selected, const char* badge, int indent, bool* expanded)
{
    const float h = Sc(kNavRowH);
    char id_buf[256];
    HiddenId(id_buf, IM_COUNTOF(id_buf), "fluent_nav", label);
    const bool raw_clicked = ImGui::InvisibleButton(id_buf, ImVec2(ImGui::GetContentRegionAvail().x, h), ImGuiButtonFlags_EnableNav);
    const ImGuiID id = ImGui::GetID(id_buf);
    const bool clicked = raw_clicked;
    const float indent_x = Sc(ImMax(indent, 0) * 16.0f);
    const ImRect row_rect(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
    const float chev_hit_w = (expanded != nullptr && !s_nav_compact) ? Sc(24.0f) : 0.0f;
    bool toggle_click = false;
    if (raw_clicked && expanded != nullptr && !s_nav_compact)
    {
        const float mx = ImGui::GetMousePos().x;
        if (mx >= row_rect.Min.x + indent_x && mx <= row_rect.Min.x + indent_x + chev_hit_w)
            toggle_click = true;
    }
    if (toggle_click)
        *expanded = !*expanded;
    // 键盘: 展开项在获得焦点后可用左右键折叠/展开(不占用回车/空格, 它们仍然激活条目)
    if (expanded != nullptr && ImGui::IsItemFocused())
    {
        ImGui::SetKeyOwner(ImGuiKey_LeftArrow, id);
        ImGui::SetKeyOwner(ImGuiKey_RightArrow, id);
        if (ImGui::IsKeyPressed(ImGuiKey_RightArrow, true)) *expanded = true;
        if (ImGui::IsKeyPressed(ImGuiKey_LeftArrow, true))  *expanded = false;
    }
    const float ah = EaseAnim(Mix2(id, 1), (ImGui::IsItemHovered() && !ImGui::IsItemActive()) ? 1.0f : 0.0f);
    const float ap = EaseAnim(Mix2(id, 2), ImGui::IsItemActive() ? 1.0f : 0.0f);
    const float as = EaseAnim(Mix2(id, 3), selected ? 1.0f : 0.0f);
    const float ae = expanded != nullptr ? EaseAnim(Mix2(id, 4), *expanded ? 1.0f : 0.0f) : 0.0f;

    const ImRect r(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
    const float content_x = r.Min.x + indent_x + chev_hit_w;
    const float rounding = Sc(g_metrics.CornerRadius);
    ImDrawList* dl = ImGui::GetWindowDrawList();

    const ImVec4 base = Mix(Mix(ImVec4(0, 0, 0, 0), g_palette.SubtleHover, ah), g_palette.SubtlePressed, ap);
    dl->AddRectFilled(r.Min, r.Max, U32(Mix(base, g_palette.SelectionFill, as)), rounding);
    if (as > 0.01f)
    {
        const float bar_h = ImMax(Sc(14.0f), h * 0.42f) * as;
        const float bar_w = ImMax(2.0f, Sc(3.0f));
        const ImVec2 b0(content_x + Sc(1.0f), r.GetCenter().y - bar_h * 0.5f);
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
            ir = ImRect(ImVec2(content_x + Sc(kIconPadL), r.Min.y),
                        ImVec2(content_x + Sc(kIconPadL) + Sc(24.0f), r.Max.y));
        }
        DrawIconGlyph(ir, glyph, U32(text_col), icon_sz);
    }

    // 紧凑模式只显示图标: 标签必须整条不画, 否则会被面板边界裁出半个字
    if (s_nav_show_text)
    {
        PushText(selected ? TextVariant::BodyStrong : TextVariant::Body);
        const ImVec2 tsz = ImGui::CalcTextSize(label, nullptr, true);
        ImGui::PushStyleColor(ImGuiCol_Text, text_col);
        ImGui::RenderText(ImVec2(content_x + (glyph != 0 ? Sc(40.0f) : Sc(16.0f)), r.GetCenter().y - tsz.y * 0.5f), label, nullptr, true);
        ImGui::PopStyleColor();
        PopText();
    }

    if (!s_nav_compact)
    {
        if (expanded != nullptr)
        {
            const ImVec2 c(r.Min.x + indent_x + Sc(12.0f), r.GetCenter().y);
            const float arrow_box = Sc(18.0f);
            DrawExpandChevron(ImRect(ImVec2(c.x - arrow_box * 0.5f, c.y - arrow_box * 0.5f),
                                     ImVec2(c.x + arrow_box * 0.5f, c.y + arrow_box * 0.5f)),
                              ae, U32(text_col),
                              ImGui::GetStyle().FontSizeBase * (g_metrics.IconSize / 16.0f));
        }
        if (badge != nullptr && badge[0] != '\0')
        {
            const float tw = ImGui::CalcTextSize(badge).x;
            const float bh = Sc(18.0f);
            const float bw = tw + Sc(12.0f);
            const ImVec2 bmin(r.Max.x - Sc(10.0f) - bw, r.GetCenter().y - bh * 0.5f);
            const ImVec2 bmax(bmin.x + bw, bmin.y + bh);
            dl->AddRectFilled(bmin, bmax, U32(g_palette.Accent), bh * 0.5f);
            dl->AddText(ImVec2(bmin.x + Sc(6.0f), bmin.y + (bh - ImGui::GetTextLineHeight()) * 0.5f),
                        U32(g_palette.TextOnAccent), badge);
        }
    }
    return clicked && !toggle_click;
}

bool NavItem(const char* label, ImWchar glyph, bool selected)
{
    return NavItemEx(label, glyph, selected, nullptr, 0, nullptr);
}

void NavPaneFooter(int rows)
{
    const float need = ImMax(1, rows) * (Sc(kNavRowH) + Sc(1.0f)) + Sc(8.0f);
    const float y = ImGui::GetWindowHeight() - need;
    if (y > ImGui::GetCursorPosY())
        ImGui::SetCursorPosY(y);
}

namespace {
const char* kNavTopFirstKey = "##fluent_navtop_first";

void NavTopNextItem()
{
    ImGuiStorage* st = ImGui::GetStateStorage();
    const ImGuiID key = ImGui::GetID(kNavTopFirstKey);
    if (!st->GetBool(key, true))
        ImGui::SameLine(0.0f, Sc(4.0f));
    st->SetBool(key, false);
}
} // namespace

bool BeginNavigationViewTop(const char* id, float height)
{
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(Sc(8.0f), Sc(4.0f)));
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, Sc(g_metrics.CornerRadius));
    ImGui::PushStyleVar(ImGuiStyleVar_ChildBorderSize, ImMax(1.0f, Sc(1.0f)));
    ImGui::PushStyleColor(ImGuiCol_ChildBg, g_palette.CardBackground);
    ImGui::PushStyleColor(ImGuiCol_Border, g_palette.CardBorder);
    const bool visible = ImGui::BeginChild(id, ImVec2(0.0f, Sc(height)),
        ImGuiChildFlags_Borders | ImGuiChildFlags_AlwaysUseWindowPadding,
        ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_NoSavedSettings);
    ImGui::GetStateStorage()->SetBool(ImGui::GetID(kNavTopFirstKey), true);
    return visible;
}

void EndNavigationViewTop()
{
    ImGui::EndChild();
    ImGui::PopStyleColor(2);
    ImGui::PopStyleVar(3);
}

bool NavTopItem(const char* label, ImWchar glyph, bool selected)
{
    NavTopNextItem();
    const float pad = Sc(12.0f);
    const float icon_sz = Sc(g_metrics.IconSize);
    const ImVec2 tsz = ImGui::CalcTextSize(label ? label : "", nullptr, true);
    const float gap = (glyph != 0 && tsz.x > 0.0f) ? Sc(6.0f) : 0.0f;
    const float w = pad * 2.0f + (glyph != 0 ? icon_sz : 0.0f) + gap + tsz.x;
    const float h = ImMax(Sc(32.0f), tsz.y + Sc(8.0f));
    char id_buf[256];
    HiddenId(id_buf, IM_COUNTOF(id_buf), "fluent_navtop", label);
    const bool clicked = ImGui::InvisibleButton(id_buf, ImVec2(w, h), ImGuiButtonFlags_EnableNav);
    const ImGuiID id = ImGui::GetID(id_buf);
    const float ah = EaseAnim(Mix2(id, 1), (ImGui::IsItemHovered() && !ImGui::IsItemActive()) ? 1.0f : 0.0f);
    const float ap = EaseAnim(Mix2(id, 2), ImGui::IsItemActive() ? 1.0f : 0.0f);
    const float as = EaseAnim(Mix2(id, 3), selected ? 1.0f : 0.0f);
    const ImRect r(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
    const float rounding = Sc(g_metrics.CornerRadius);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    dl->AddRectFilled(r.Min, r.Max, U32(Mix(Mix(ImVec4(0, 0, 0, 0), g_palette.SubtleHover, ah), g_palette.SubtlePressed, ap)), rounding);
    const ImVec4 txt = Mix(g_palette.TextSecondary, g_palette.TextPrimary, ImMax(as, ah));
    float x = r.Min.x + pad;
    if (glyph != 0)
    {
        const ImRect ir(ImVec2(x, r.GetCenter().y - icon_sz * 0.5f), ImVec2(x + icon_sz, r.GetCenter().y + icon_sz * 0.5f));
        DrawIconGlyph(ir, glyph, U32(txt), ImGui::GetStyle().FontSizeBase * (g_metrics.IconSize / 16.0f));
        x += icon_sz + gap;
    }
    if (label != nullptr && label[0] != '\0')
    {
        if (selected) PushText(TextVariant::BodyStrong);
        dl->AddText(ImVec2(x, r.GetCenter().y - tsz.y * 0.5f), U32(txt), label);
        if (selected) PopText();
    }
    if (as > 0.01f)
    {
        const float bw = ImMax(Sc(18.0f), w * 0.35f) * as;
        const float bh = ImMax(2.0f, Sc(3.0f));
        const float bx = r.GetCenter().x - bw * 0.5f;
        dl->AddRectFilled(ImVec2(bx, r.Max.y - bh), ImVec2(bx + bw, r.Max.y), U32(WithAlpha(g_palette.Accent, as)), bh);
    }
    if (ImGui::IsItemFocused())
        DrawFocusRingAt(r, rounding);
    return clicked;
}

bool NavSearchBox(const char* id, char* buf, size_t buf_size, const char* hint)
{
    PreLabel(id);
    if (buf == nullptr || buf_size == 0)
        return false;
    char id_buf[256];
    HiddenId(id_buf, IM_COUNTOF(id_buf), "fluent_navsearch", id);
    ImGui::PushID(id_buf);
    const float w = ImMax(ImGui::CalcItemWidth(), Sc(160.0f));
    const float pad_y = ImMax(4.0f, (Sc(30.0f) - ImGui::GetFontSize()) * 0.5f);
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, Sc(g_metrics.CornerRadius));
    ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, ImMax(1.0f, Sc(1.0f)));
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(Sc(28.0f), pad_y));
    ImGui::PushStyleColor(ImGuiCol_FrameBg, g_palette.ControlFill);
    ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, g_palette.ControlFillHover);
    ImGui::PushStyleColor(ImGuiCol_FrameBgActive, g_palette.ControlFill);
    ImGui::PushStyleColor(ImGuiCol_Border, g_palette.ControlBorder);
    ImGui::SetNextItemWidth(w);
    const bool changed = ImGui::InputTextWithHint("##search", hint ? hint : "", buf, buf_size);
    const ImRect r(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
    const bool focused = ImGui::IsItemFocused();
    ImGui::PopStyleColor(4);
    ImGui::PopStyleVar(3);
    // 放大镜画在输入框左侧预留的 padding 区
    const float side = Sc(g_metrics.IconSize);
    const ImRect ir(ImVec2(r.Min.x + Sc(9.0f), r.GetCenter().y - side * 0.5f),
                    ImVec2(r.Min.x + Sc(9.0f) + side, r.GetCenter().y + side * 0.5f));
    DrawIconGlyph(ir, Icon::Search, U32(focused ? g_palette.TextPrimary : g_palette.TextSecondary),
                  ImGui::GetStyle().FontSizeBase * (g_metrics.IconSize / 16.0f));
    ImGui::PopID();
    return changed;
}

} // namespace Fluent
