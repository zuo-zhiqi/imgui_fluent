// widgets/tree.cpp - 树形控件 / Expander 实现
#include "im_fluent_internal.h"

namespace Fluent {
using namespace Detail;

namespace {

// 树节点的通用绘制。check 非空时在箭头与标签之间画复选框(checked/mixed 控制外观)。
// 返回 open 状态; *clicked 写入"点击了行本身(非复选框)"。
bool TreeNodeCore(const char* label, bool default_open, bool indent_children, bool* check,
                  bool* mixed, bool* changed)
{
    const ImGuiID id = ImGui::GetID(label);
    ImGuiStorage* st = ImGui::GetStateStorage();
    bool open = st->GetBool(id, default_open);

    const ImVec2 tsz = ImGui::CalcTextSize(label, nullptr, true);
    const float row_h = ImMax(Sc(30.0f), tsz.y + Sc(10.0f));
    const float w = ImGui::GetContentRegionAvail().x;
    const float check_w = (check != nullptr) ? Sc(26.0f) : 0.0f;
    const float arrow_x = Sc(14.0f);
    const float check_x = arrow_x + Sc(14.0f);
    const float label_x = arrow_x + Sc(12.0f) + check_w;

    char btn_id[256];
    HiddenId(btn_id, IM_COUNTOF(btn_id), "fluent_tree", label);
    const bool raw_clicked = ImGui::InvisibleButton(btn_id, ImVec2(w, row_h), ImGuiButtonFlags_EnableNav | ImGuiButtonFlags_AllowOverlap);
    bool clicked = raw_clicked;

    const ImGuiID row_id = ImGui::GetID(btn_id);
    const ImRect r(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
    if (raw_clicked && check != nullptr)
    {
        const float mx = ImGui::GetMousePos().x;
        if (mx >= r.Min.x + check_x && mx <= r.Min.x + check_x + Sc(18.0f))
        {
            *check = !*check;
            if (changed) *changed = true;
            clicked = false;
        }
    }
    if (clicked)
    {
        open = !open;
        st->SetBool(id, open);
    }

    // 键盘: 获得焦点后左右方向键折叠/展开
    if (ImGui::IsItemFocused())
    {
        ImGui::SetKeyOwner(ImGuiKey_LeftArrow, row_id);
        ImGui::SetKeyOwner(ImGuiKey_RightArrow, row_id);
        if (ImGui::IsKeyPressed(ImGuiKey_RightArrow, true)) open = true;
        if (ImGui::IsKeyPressed(ImGuiKey_LeftArrow, true)) open = false;
        st->SetBool(id, open);
    }

    const float ah = EaseAnim(Mix2(row_id, 1), ImGui::IsItemHovered() ? 1.0f : 0.0f);
    const float ap = EaseAnim(Mix2(row_id, 3), ImGui::IsItemActive() ? 1.0f : 0.0f);
    const float aa = EaseAnim(Mix2(row_id, 2), open ? 1.0f : 0.0f); // 箭头旋转 0=右 90°=下
    const float ac = check != nullptr ? EaseAnim(Mix2(row_id, 4), (*check || (mixed && *mixed)) ? 1.0f : 0.0f) : 0.0f;

    const float rounding = Sc(g_metrics.CornerRadius);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImVec4 pad = Mix(Mix(ImVec4(0, 0, 0, 0), g_palette.SubtleHover, ah), g_palette.SubtlePressed, ap);
    dl->AddRectFilled(r.Min, r.Max, U32(pad), rounding);

    // 展开箭头: 图标字体的宽 Chevron(与分页按钮/IconButton 同款), 右/下交叉淡入
    const ImVec2 c(r.Min.x + arrow_x, r.GetCenter().y);
    const float arrow_box = Sc(18.0f);
    DrawExpandChevron(ImRect(ImVec2(c.x - arrow_box * 0.5f, c.y - arrow_box * 0.5f),
                             ImVec2(c.x + arrow_box * 0.5f, c.y + arrow_box * 0.5f)),
                      aa, U32(g_palette.TextSecondary),
                      ImGui::GetStyle().FontSizeBase * (g_metrics.IconSize / 16.0f));

    if (check != nullptr)
    {
        const float box = Sc(18.0f);
        const ImRect br(ImVec2(r.Min.x + check_x, r.GetCenter().y - box * 0.5f),
                        ImVec2(r.Min.x + check_x + box, r.GetCenter().y + box * 0.5f));
        const float br_round = Sc(4.0f);
        const ImVec4 fill = Mix(g_palette.ControlFill, g_palette.Accent, ac);
        dl->AddRectFilled(br.Min, br.Max, U32(fill), br_round);
        dl->AddRect(br.Min + ImVec2(0.5f, 0.5f), br.Max - ImVec2(0.5f, 0.5f), U32(Mix(g_palette.ControlBorder, g_palette.Accent, ac)), br_round, 0, ImMax(1.0f, Sc(1.0f)));
        if (mixed && *mixed)
        {
            const float mw = box * 0.5f;
            const ImVec2 mc = br.GetCenter();
            dl->AddLine(ImVec2(mc.x - mw * 0.5f, mc.y), ImVec2(mc.x + mw * 0.5f, mc.y), U32(g_palette.TextOnAccent), ImMax(1.5f, Sc(2.0f)));
        }
        else if (ac > 0.05f)
        {
            DrawIconGlyph(br, Icon::CheckMark, U32(WithAlpha(g_palette.TextOnAccent, ac)), ImGui::GetStyle().FontSizeBase * 0.72f);
        }
    }

    ImGui::PushStyleColor(ImGuiCol_Text, g_palette.TextPrimary);
    ImGui::RenderText(ImVec2(r.Min.x + label_x, r.GetCenter().y - tsz.y * 0.5f), label, nullptr, true);
    ImGui::PopStyleColor();
    if (open && indent_children)
        ImGui::Indent(Sc(20.0f));
    return open;
}

} // namespace

bool TreeNode(const char* label) { return TreeNodeCore(label, false, true, nullptr, nullptr, nullptr); }
bool TreeNodeEx(const char* label, bool default_open) { return TreeNodeCore(label, default_open, true, nullptr, nullptr, nullptr); }
void TreePop() { ImGui::Unindent(Sc(20.0f)); }

bool CollapsingHeader(const char* label, bool default_open)
{
    if (TreeNodeCore(label, default_open, false, nullptr, nullptr, nullptr))
    {
        ImGui::Spacing();
        return true;
    }
    ImGui::Spacing();
    return false;
}

bool TreeNodeCheck(const char* label, bool* checked, bool default_open, bool* changed)
{
    if (changed) *changed = false;
    if (checked == nullptr)
        return TreeNodeEx(label, default_open);
    return TreeNodeCore(label, default_open, true, checked, nullptr, changed);
}

bool TreeNodeTriState(const char* label, TriState* state, bool default_open, bool* changed)
{
    if (changed) *changed = false;
    if (state == nullptr)
        return TreeNodeEx(label, default_open);
    bool on = *state == TriState::On;
    bool mixed = *state == TriState::Mixed;
    bool ch = false;
    const bool open = TreeNodeCore(label, default_open, true, &on, &mixed, &ch);
    if (ch)
    {
        if (changed) *changed = true;
        *state = (*state == TriState::Off) ? TriState::On : ((*state == TriState::On) ? TriState::Off : TriState::On);
    }
    return open;
}

bool TreeNodeAction(const char* id, ImWchar glyph, const char* tooltip, bool selected)
{
    const ImVec2 prev_max = ImGui::GetItemRectMax();
    const ImVec2 prev_min = ImGui::GetItemRectMin();
    const float side = Sc(26.0f);
    const ImVec2 pos(prev_max.x - side - Sc(4.0f), (prev_min.y + prev_max.y) * 0.5f - side * 0.5f);
    const ImVec2 after = ImGui::GetCursorScreenPos();
    ImGui::SetCursorScreenPos(pos);
    ImGui::PushID(id ? id : "##fluent_tree_action");
    const bool clicked = ImGui::InvisibleButton("##action", ImVec2(side, side), ImGuiButtonFlags_EnableNav);
    const ImGuiID aid = ImGui::GetID("##action");
    const float ah = EaseAnim(Mix2(aid, 1), (ImGui::IsItemHovered() && !ImGui::IsItemActive()) ? 1.0f : 0.0f);
    const float ap = EaseAnim(Mix2(aid, 2), ImGui::IsItemActive() ? 1.0f : 0.0f);
    const float as = EaseAnim(Mix2(aid, 3), selected ? 1.0f : 0.0f);
    const ImRect r(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
    const float rounding = Sc(g_metrics.CornerRadius);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImVec4 bg = Mix(Mix(ImVec4(0, 0, 0, 0), g_palette.SubtleHover, ah), g_palette.SubtlePressed, ap);
    bg = Mix(bg, g_palette.Accent, as);
    dl->AddRectFilled(r.Min, r.Max, U32(bg), rounding);
    DrawIconGlyph(r, glyph, U32(Mix(g_palette.TextSecondary, g_palette.TextPrimary, ImMax(ah, 0.2f))),
                  ImGui::GetStyle().FontSizeBase * (g_metrics.IconSize / 16.0f));
    if (ImGui::IsItemFocused())
        DrawFocusRingAt(r, rounding);
    if (tooltip && ImGui::IsItemHovered())
        ImGui::SetTooltip("%s", tooltip);
    ImGui::PopID();
    RestoreCursorAfterOverlay(after);
    return clicked;
}

bool TreeNodeBeginDragSource(int payload)
{
    bool began = false;
    if (ImGui::BeginDragDropSource(ImGuiDragDropFlags_None))
    {
        ImGui::SetDragDropPayload("FLUENT_TREE_NODE", &payload, sizeof(payload));
        ImGui::Text("节点 #%d", payload);
        ImGui::EndDragDropSource();
        began = true;
    }
    return began;
}

bool TreeNodeAcceptDrop(int* payload)
{
    bool accepted = false;
    if (ImGui::BeginDragDropTarget())
    {
        if (const ImGuiPayload* p = ImGui::AcceptDragDropPayload("FLUENT_TREE_NODE"))
        {
            if (p->Data != nullptr && p->DataSize == (int)sizeof(int))
            {
                if (payload) *payload = *(const int*)p->Data;
                accepted = true;
            }
        }
        ImGui::EndDragDropTarget();
    }
    return accepted;
}

} // namespace Fluent
