// widgets/tool_bar.cpp - 工具栏与工具按钮实现
#include "im_fluent_internal.h"

namespace Fluent {
using namespace Detail;

namespace {

const char* kFirstKey = "##fluent_toolbar_first";

void ToolBarNextItem()
{
    ImGuiStorage* st = ImGui::GetStateStorage();
    const ImGuiID key = ImGui::GetID(kFirstKey);
    if (!st->GetBool(key, true))
        ImGui::SameLine(0.0f, Sc(4.0f));
    st->SetBool(key, false);
}

void DrawGlyph(ImWchar glyph, const ImRect& r, const ImVec4& col, float size)
{
    char utf8[5] = {};
    EncodeUtf8(glyph, utf8);
    if (g_icon_font)
        ImGui::PushFont(g_icon_font, size);
    const ImVec2 sz = ImGui::CalcTextSize(utf8);
    ImGui::PushStyleColor(ImGuiCol_Text, col);
    ImGui::RenderText(ImVec2(r.GetCenter().x - sz.x * 0.5f, r.GetCenter().y - sz.y * 0.5f), utf8);
    ImGui::PopStyleColor();
    if (g_icon_font)
        ImGui::PopFont();
}

} // namespace

bool BeginToolBar(const char* str_id, float height)
{
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(Sc(8.0f), Sc(4.0f)));
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, Sc(g_metrics.CornerRadius));
    ImGui::PushStyleVar(ImGuiStyleVar_ChildBorderSize, ImMax(1.0f, Sc(1.0f)));
    ImGui::PushStyleColor(ImGuiCol_ChildBg, g_palette.CardBackground);
    ImGui::PushStyleColor(ImGuiCol_Border, g_palette.CardBorder);
    const bool visible = ImGui::BeginChild(str_id, ImVec2(0.0f, Sc(height)),
        ImGuiChildFlags_Borders | ImGuiChildFlags_AlwaysUseWindowPadding,
        ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_NoSavedSettings);
    ImGui::GetStateStorage()->SetBool(ImGui::GetID(kFirstKey), true);
    return visible;
}

void EndToolBar()
{
    ImGui::EndChild();
    ImGui::PopStyleColor(2);
    ImGui::PopStyleVar(3);
}

bool ToolButton(const char* label, ImWchar glyph, bool selected, bool has_menu, const ImVec2& size_arg)
{
    ToolBarNextItem();

    const float h = Sc(g_metrics.ControlHeight);
    const float pad = Sc(8.0f);
    const float icon_sz = Sc(g_metrics.IconSize);
    const ImVec2 tsz = ImGui::CalcTextSize(label, nullptr, true);
    float w = pad * 2.0f + tsz.x;
    if (glyph != 0)
        w += icon_sz + (tsz.x > 0.0f ? Sc(6.0f) : 0.0f);
    if (has_menu)
        w += Sc(16.0f);

    ImVec2 size(w, h);
    if (size_arg.x != 0.0f) size.x = size_arg.x;
    if (size_arg.y != 0.0f) size.y = size_arg.y;

    ImGui::InvisibleButton(label, size, ImGuiButtonFlags_EnableNav);
    const bool clicked = ImGui::IsItemClicked(ImGuiMouseButton_Left);
    const ImGuiID id = ImGui::GetID(label);
    const bool hovered = ImGui::IsItemHovered();
    const bool held = ImGui::IsItemActive();
    const float ah = EaseAnim(Mix2(id, 1), hovered && !held ? 1.0f : 0.0f);
    const float ap = EaseAnim(Mix2(id, 2), held ? 1.0f : 0.0f);
    const float as = EaseAnim(Mix2(id, 3), selected ? 1.0f : 0.0f);

    ImVec4 bg = Mix(Mix(ImVec4(0, 0, 0, 0), g_palette.SubtleHover, ah), g_palette.SubtlePressed, ap);
    bg = Mix(bg, g_palette.Accent, as);
    const ImVec4 txt = Mix(g_palette.TextPrimary, g_palette.TextOnAccent, as);
    const ImVec4 txt_icon = Mix(g_palette.TextSecondary, g_palette.TextOnAccent, as);

    const ImRect r(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
    ImDrawList* dl = ImGui::GetWindowDrawList();
    dl->AddRectFilled(r.Min, r.Max, U32(bg), Sc(g_metrics.CornerRadius));

    float x = r.Min.x + pad;
    if (glyph != 0)
    {
        const ImRect ir(x, r.Min.y, x + icon_sz, r.Max.y);
        DrawGlyph(glyph, ir, txt_icon, ImGui::GetStyle().FontSizeBase * (icon_sz / 16.0f) * 1.5f);
        x += icon_sz + (tsz.x > 0.0f ? Sc(6.0f) : 0.0f);
    }
    if (tsz.x > 0.0f)
    {
        ImGui::PushStyleColor(ImGuiCol_Text, txt);
        ImGui::RenderText(ImVec2(x, r.GetCenter().y - tsz.y * 0.5f), label, nullptr, true);
        ImGui::PopStyleColor();
    }
    if (has_menu)
    {
        const ImRect cr(r.Max.x - pad - Sc(10.0f), r.Min.y, r.Max.x - pad, r.Max.y);
        DrawGlyph(Icon::ChevronDown, cr, txt_icon, ImGui::GetStyle().FontSizeBase * 0.70f);
    }

    DrawFocusRing(r, Sc(g_metrics.CornerRadius));
    return clicked;
}

void ToolBarSeparator()
{
    ToolBarNextItem();
    ImGuiStorage* st = ImGui::GetStateStorage();
    const ImGuiID counter_key = ImGui::GetID("##fluent_toolbar_sep");
    const int n = st->GetInt(counter_key, 0);
    st->SetInt(counter_key, n + 1);

    ImGui::PushID(n);
    ImGui::InvisibleButton("##sep", ImVec2(Sc(9.0f), Sc(g_metrics.ControlHeight)));
    const ImRect r(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
    ImGui::GetWindowDrawList()->AddLine(ImVec2(r.GetCenter().x, r.Min.y + Sc(4.0f)),
                                        ImVec2(r.GetCenter().x, r.Max.y - Sc(4.0f)),
                                        U32(g_palette.Divider), ImMax(1.0f, Sc(1.0f)));
    ImGui::PopID();
}

} // namespace Fluent
