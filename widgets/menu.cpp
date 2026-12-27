// widgets/menu.cpp - 菜单/弹出层 Fluent 封装实现
#include "im_fluent_internal.h"

namespace Fluent {
using namespace Detail;

// WinUI MenuFlyout: 圆角、宽松内边距、条目悬停垫色
static void PushMenuStyle()
{
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(Sc(4.0f), Sc(4.0f)));
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(Sc(10.0f), Sc(6.0f)));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(Sc(4.0f), Sc(1.0f)));
}

static void PopMenuStyle()
{
    ImGui::PopStyleVar(3);
}

bool BeginMenuBar()
{
    PushMenuStyle();
    const bool open = ImGui::BeginMenuBar();
    if (!open)
        PopMenuStyle(); // ImGui 约定: 返回 false 时不得调用 EndMenuBar
    return open;
}

void EndMenuBar()
{
    ImGui::EndMenuBar();
    PopMenuStyle();
}

bool BeginMainMenuBar()
{
    PushMenuStyle();
    const bool open = ImGui::BeginMainMenuBar();
    if (!open)
        PopMenuStyle(); // ImGui 内部已配对弹出
    return open;
}

void EndMainMenuBar()
{
    ImGui::EndMainMenuBar();
    PopMenuStyle();
}

// WinUI MenuFlyout 有最小宽度。所有经 Fluent 包装的菜单/弹出层都套上同样的下限,
// 否则只有"打开 Ctrl+O"这类短菜单项时弹出层会窄得像被挤扁。
// (BeginMenu / BeginPopup / BeginPopupContextItem 在未打开时会自行清掉 NextWindowData, 不会泄漏。)
static void PushMenuMinWidth()
{
    ImGui::SetNextWindowSizeConstraints(ImVec2(Sc(200.0f), 0.0f), ImVec2(FLT_MAX, FLT_MAX));
}

bool BeginMenu(const char* label, bool enabled)
{
    PushMenuStyle();
    PushMenuMinWidth();
    const bool open = ImGui::BeginMenu(label, enabled);
    if (!open)
        PopMenuStyle();
    return open;
}

void EndMenu()
{
    ImGui::EndMenu();
    PopMenuStyle();
}

bool MenuItem(const char* label, const char* shortcut, bool selected, bool enabled)
{
    return ImGui::MenuItem(label, shortcut, selected, enabled);
}

bool MenuItem(const char* label, const char* shortcut, bool* p_selected, bool enabled)
{
    return ImGui::MenuItem(label, shortcut, p_selected, enabled);
}

bool BeginPopup(const char* str_id, ImGuiWindowFlags flags)
{
    PushMenuStyle();
    PushMenuMinWidth();
    const bool open = ImGui::BeginPopup(str_id, flags);
    if (!open)
        PopMenuStyle();
    return open;
}

bool BeginPopupContextItem(const char* str_id, ImGuiPopupFlags popup_flags)
{
    PushMenuStyle();
    PushMenuMinWidth();
    const bool open = ImGui::BeginPopupContextItem(str_id, popup_flags);
    if (!open)
        PopMenuStyle();
    return open;
}

void EndPopup()
{
    ImGui::EndPopup();
    PopMenuStyle();
}

bool BeginTooltip()
{
    PushMenuStyle();
    const bool open = ImGui::BeginTooltip();
    if (!open)
        PopMenuStyle(); // ImGui 约定: 返回 false 时不得调用 EndTooltip
    return open;
}

void EndTooltip()
{
    ImGui::EndTooltip();
    PopMenuStyle();
}

namespace {

// 菜单项通用绘制: 图标列 + 标签 + 右侧快捷键 + 左侧对勾。返回是否被点击。
bool MenuRowCore(const char* label, ImWchar glyph, const char* shortcut, bool selected, bool enabled,
                 bool has_check_column, bool is_mixed_check)
{
    (void)is_mixed_check;
    if (label == nullptr) label = "";
    const char* visible_end = ImGui::FindRenderedTextEnd(label);
    const float line_h = ImGui::GetTextLineHeight();
    const float h = ImMax(Sc(32.0f), line_h + Sc(12.0f));
    const float pad = Sc(12.0f);
    const float check_w = has_check_column ? Sc(22.0f) : 0.0f;
    const float icon_w = (glyph != 0) ? Sc(22.0f) : 0.0f;
    const float shortcut_w = (shortcut && shortcut[0]) ? ImGui::CalcTextSize(shortcut).x + Sc(20.0f) : 0.0f;
    const float label_w = ImGui::CalcTextSize(label, visible_end).x;
    const float avail_w = ImGui::GetContentRegionAvail().x;
    // WinUI MenuFlyout: 弹出菜单有最小宽度, 条目留白也更宽松; 否则只有"复制 Ctrl+C"这么窄,
    // 看起来像被挤扁了。这里让每个条目至少 200 逻辑像素宽, 弹出层会跟着撑开。
    const float min_w = Sc(200.0f);
    const float content_w = pad * 2.0f + check_w + icon_w + label_w + shortcut_w + Sc(8.0f);
    const float w = ImMax(ImMax(avail_w, min_w), content_w);

    ImGui::PushID(label);
    const bool clicked = ImGui::InvisibleButton("##item", ImVec2(w, h), ImGuiButtonFlags_EnableNav);
    const ImGuiID id = ImGui::GetID("##item");
    ImGui::PopID();
    const bool hovered = ImGui::IsItemHovered();
    const bool held = ImGui::IsItemActive();
    const bool focused = ImGui::IsItemFocused();
    const bool real_click = clicked && enabled;

    const float ah = EaseAnim(Mix2(id, 1), (hovered && enabled && !held) ? 1.0f : 0.0f);
    const float ap = EaseAnim(Mix2(id, 2), (held && enabled) ? 1.0f : 0.0f);
    const ImRect r(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
    const float rounding = Sc(g_metrics.CornerRadius);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImVec4 bg = Mix(Mix(ImVec4(0, 0, 0, 0), g_palette.SubtleHover, ah), g_palette.SubtlePressed, ap);
    dl->AddRectFilled(r.Min, r.Max, U32(bg), rounding);
    const float alpha = enabled ? 1.0f : ImGui::GetStyle().DisabledAlpha;
    const ImVec4 text_col = WithAlpha(g_palette.TextPrimary, alpha);
    const ImVec4 sec_col = WithAlpha(g_palette.TextSecondary, alpha);

    float x = r.Min.x + pad;
    if (has_check_column)
    {
        if (selected)
            DrawIconGlyph(ImRect(ImVec2(x + Sc(2.0f), r.GetCenter().y - Sc(7.0f)),
                                 ImVec2(x + Sc(16.0f), r.GetCenter().y + Sc(7.0f))),
                          Icon::CheckMark, U32(text_col), ImGui::GetStyle().FontSizeBase * 0.72f);
        x += check_w;
    }
    if (glyph != 0)
    {
        DrawIconGlyph(ImRect(ImVec2(x + Sc(2.0f), r.GetCenter().y - Sc(9.0f)),
                             ImVec2(x + Sc(20.0f), r.GetCenter().y + Sc(9.0f))),
                      glyph, U32(sec_col), ImGui::GetStyle().FontSizeBase * (g_metrics.IconSize / 16.0f));
        x += icon_w;
    }
    dl->PushClipRect(ImVec2(x, r.Min.y), ImVec2(r.Max.x - shortcut_w - Sc(4.0f), r.Max.y), true);
    dl->AddText(ImVec2(x, r.GetCenter().y - line_h * 0.5f), U32(text_col), label, visible_end);
    dl->PopClipRect();
    if (shortcut_w > 0.0f)
    {
        const float sw = ImGui::CalcTextSize(shortcut).x;
        dl->AddText(ImVec2(r.Max.x - pad - sw, r.GetCenter().y - line_h * 0.5f), U32(sec_col), shortcut);
    }
    if (focused)
        DrawFocusRingAt(r, rounding);
    return real_click;
}

} // namespace

bool MenuItemIcon(const char* label, ImWchar glyph, const char* shortcut, bool selected, bool enabled)
{
    return MenuRowCore(label, glyph, shortcut, selected, enabled, true, false);
}

bool MenuItemToggle(const char* label, bool* selected, const char* shortcut, bool enabled)
{
    const bool now = selected && *selected;
    if (MenuRowCore(label, 0, shortcut, now, enabled, true, false) && selected)
    {
        *selected = !*selected;
        return true;
    }
    return false;
}

bool MenuItemRadio(const char* label, bool* selected, const char* shortcut, bool enabled)
{
    const bool now = selected && *selected;
    if (MenuRowCore(label, 0, shortcut, now, enabled, true, false))
    {
        if (selected) *selected = true;
        return true;
    }
    return false;
}

void MenuSeparator()
{
    Separator();
}

void MenuHeader(const char* text)
{
    if (text == nullptr) text = "";
    const float line_h = ImGui::GetTextLineHeight();
    const float w = ImGui::GetContentRegionAvail().x;
    const ImVec2 pos = ImGui::GetCursorScreenPos();
    ImGui::Dummy(ImVec2(w, line_h + Sc(4.0f)));
    ImGui::GetWindowDrawList()->AddText(ImVec2(pos.x + Sc(12.0f), pos.y + Sc(2.0f)),
                                        U32(g_palette.TextTertiary), text);
}

} // namespace Fluent
