// widgets/tree.cpp - 树形控件 / Expander 实现
#include "im_fluent_internal.h"

namespace Fluent {
using namespace Detail;

static bool TreeNodeCore(const char* label, bool default_open, bool indent_children)
{
    const ImGuiID id = ImGui::GetID(label);
    ImGuiStorage* st = ImGui::GetStateStorage();
    bool open = st->GetBool(id, default_open);

    const ImVec2 tsz = ImGui::CalcTextSize(label, nullptr, true);
    const float row_h = ImMax(Sc(30.0f), tsz.y + Sc(10.0f));
    const float w = ImGui::GetContentRegionAvail().x;

    char btn_id[256];
    HiddenId(btn_id, IM_COUNTOF(btn_id), "fluent_tree", label);
    ImGui::InvisibleButton(btn_id, ImVec2(w, row_h), ImGuiButtonFlags_EnableNav);
    if (ImGui::IsItemClicked(ImGuiMouseButton_Left))
    {
        open = !open;
        st->SetBool(id, open);
    }

    const float ah = EaseAnim(Mix2(id, 1), ImGui::IsItemHovered() ? 1.0f : 0.0f);
    const float ap = EaseAnim(Mix2(id, 3), ImGui::IsItemActive() ? 1.0f : 0.0f);
    const float aa = EaseAnim(Mix2(id, 2), open ? 1.0f : 0.0f); // 箭头旋转 0=右 90°=下

    const ImRect r(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
    const float rounding = Sc(g_metrics.CornerRadius);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImVec4 pad = Mix(Mix(ImVec4(0, 0, 0, 0), g_palette.SubtleHover, ah), g_palette.SubtlePressed, ap);
    dl->AddRectFilled(r.Min, r.Max, U32(pad), rounding);

    // 人字形箭头(手动绘制, 不依赖图标字体)
    const float s = ImMax(3.0f, Sc(4.5f));
    const ImVec2 c(r.Min.x + Sc(14.0f), r.GetCenter().y);
    const float ang = ImLerp(0.0f, IM_PI * 0.5f, aa);
    const float cs = cosf(ang), sn = sinf(ang);
    const ImVec2 dir(cs, sn);
    // 两翼 = 反向量旋转 ±150°
    const float ca = cosf(2.61799f), sa = sinf(2.61799f); // 150°
    const ImVec2 w1(dir.x * ca - dir.y * sa, dir.x * sa + dir.y * ca);
    const ImVec2 w2(dir.x * ca + dir.y * sa, -dir.x * sa + dir.y * ca);
    const ImVec2 tip(c.x + dir.x * s, c.y + dir.y * s);
    const ImU32 arrow_col = U32(g_palette.TextSecondary);
    const float thick = ImMax(1.0f, Sc(1.5f));
    dl->AddLine(tip, ImVec2(c.x + w1.x * s, c.y + w1.y * s), arrow_col, thick);
    dl->AddLine(tip, ImVec2(c.x + w2.x * s, c.y + w2.y * s), arrow_col, thick);

    ImGui::PushStyleColor(ImGuiCol_Text, g_palette.TextPrimary);
    ImGui::RenderText(ImVec2(r.Min.x + Sc(26.0f), r.GetCenter().y - tsz.y * 0.5f), label, nullptr, true);
    ImGui::PopStyleColor();
    DrawFocusRing(r, rounding);

    if (open && indent_children)
        ImGui::Indent(Sc(20.0f));
    return open;
}

bool TreeNode(const char* label) { return TreeNodeCore(label, false, true); }
bool TreeNodeEx(const char* label, bool default_open) { return TreeNodeCore(label, default_open, true); }
void TreePop() { ImGui::Unindent(Sc(20.0f)); }

bool CollapsingHeader(const char* label, bool default_open)
{
    if (TreeNodeCore(label, default_open, false))
    {
        ImGui::Spacing();
        return true;
    }
    ImGui::Spacing();
    return false;
}

} // namespace Fluent
