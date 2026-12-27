// widgets/roller.cpp - 滚轮选择器实现
#include "im_fluent_internal.h"

namespace Fluent {
using namespace Detail;

bool Roller(const char* label, const char* const* items, int count, int* index,
            int visible_rows, float width)
{
    PreLabel(label);
    if (items == nullptr || index == nullptr || count <= 0)
        return false;

    char id_buf[256];
    HiddenId(id_buf, IM_COUNTOF(id_buf), "fluent_roller", label);

    visible_rows = ImClamp(visible_rows, 1, 11);
    if ((visible_rows & 1) == 0)
        visible_rows++; // 让选中行正好落在几何中心

    *index = ImClamp(*index, 0, count - 1);

    const float row_h = ImGui::GetTextLineHeight() + Sc(10.0f);
    const float pad = Sc(4.0f);
    const float w = width > 0.0f ? Sc(width) : ImGui::CalcItemWidth();
    const float h = row_h * (float)visible_rows + pad * 2.0f;

    ImGui::InvisibleButton(id_buf, ImVec2(w, h), ImGuiButtonFlags_EnableNav);
    const ImGuiID id = ImGui::GetID(id_buf);
    const bool hovered = ImGui::IsItemHovered();
    const bool focused = ImGui::IsItemFocused();
    const ImRect r(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
    ImGuiStorage* st = ImGui::GetStateStorage();
    // 状态键必须绑定到本控件的 id: 否则同窗口两个 Roller 会共用拖拽/动画/滚轮状态
    const ImGuiID anim_key  = Mix2(id, 1);
    const ImGuiID drag_key  = Mix2(id, 2);
    const ImGuiID move_key  = Mix2(id, 3);
    const ImGuiID wheel_key = Mix2(id, 4);

    ImGuiIO& io = ImGui::GetIO();
    const float dt = ImClamp(io.DeltaTime, 0.0f, 0.1f);

    int new_index = *index;
    bool changed = false;
    bool dragging = false;
    float target = (float)*index;

    if (hovered)
    {
        // 把滚轮从窗口滚动里抢过来, 否则滚动页面的同时会顺带切选项
        ImGui::SetItemKeyOwner(ImGuiKey_MouseWheelY);
        float wheel = io.MouseWheel;
        if (wheel != 0.0f)
        {
            float acc = st->GetFloat(wheel_key, 0.0f) + wheel;
            const int steps = (int)acc;
            if (steps != 0)
            {
                new_index = ImClamp(new_index - steps, 0, count - 1);
                acc -= (float)steps;
            }
            st->SetFloat(wheel_key, acc);
        }
    }

    if (focused)
    {
        // 先声明所有权, 否则 ImGui 导航会把 Up/Down 当成换焦点
        ImGui::SetKeyOwner(ImGuiKey_UpArrow, id);
        ImGui::SetKeyOwner(ImGuiKey_DownArrow, id);
        if (ImGui::IsKeyPressed(ImGuiKey_UpArrow))
            new_index = ImMax(0, new_index - 1);
        if (ImGui::IsKeyPressed(ImGuiKey_DownArrow))
            new_index = ImMin(count - 1, new_index + 1);
    }

    if (ImGui::IsItemActivated())
    {
        st->SetFloat(drag_key, (float)*index);
        st->SetFloat(move_key, 0.0f);
    }
    if (ImGui::IsItemActive())
    {
        dragging = true;
        const float moved = st->GetFloat(move_key, 0.0f) + fabsf(io.MouseDelta.y);
        st->SetFloat(move_key, moved);
        float drag = st->GetFloat(drag_key, (float)*index) - io.MouseDelta.y / row_h;
        drag = ImClamp(drag, 0.0f, (float)(count - 1));
        st->SetFloat(drag_key, drag);
        target = drag; // 拖动时显示跟手, 松手再落位
    }
    if (ImGui::IsItemDeactivated())
    {
        const float moved = st->GetFloat(move_key, 0.0f);
        float drag = st->GetFloat(drag_key, (float)*index);
        if (moved < Sc(4.0f) && ImGui::IsMouseHoveringRect(r.Min, r.Max))
        {
            // 单击: 把鼠标所在行滚到中间
            const float center_y = r.GetCenter().y;
            drag = (io.MousePos.y - center_y) / row_h + st->GetFloat(anim_key, (float)*index);
        }
        new_index = ImClamp((int)ImFloor(drag + 0.5f), 0, count - 1);
        st->SetFloat(wheel_key, 0.0f);
    }
    if (new_index != *index)
    {
        *index = new_index;
        changed = true;
    }
    if (!dragging)
        target = (float)*index;

    float anim = st->GetFloat(anim_key, (float)*index);
    anim = EaseTo(anim, target, dragging ? 30.0f : 20.0f, dt);
    st->SetFloat(anim_key, anim);

    // ------------------------------------------------------------ 绘制 ----
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const float rounding = Sc(g_metrics.CornerRadius);
    dl->AddRectFilled(r.Min, r.Max, U32(g_palette.ControlFill), rounding);
    dl->AddRect(r.Min + ImVec2(0.5f, 0.5f), r.Max - ImVec2(0.5f, 0.5f),
                U32(focused ? g_palette.Accent : g_palette.ControlBorder), rounding, 0,
                ImMax(1.0f, Sc(focused ? 2.0f : 1.0f)));
    DrawBottomBorder(dl, r, rounding, U32(g_palette.ControlBorderBottom));

    const float center_y = r.GetCenter().y;
    dl->AddRectFilled(ImVec2(r.Min.x + Sc(3.0f), center_y - row_h * 0.5f + Sc(1.0f)),
                      ImVec2(r.Max.x - Sc(3.0f), center_y + row_h * 0.5f - Sc(1.0f)),
                      U32(g_palette.SelectionFill), Sc(3.0f));

    dl->PushClipRect(r.Min + ImVec2(1.0f, 1.0f), r.Max - ImVec2(1.0f, 1.0f), true);
    ImFont* semibold = g_font_semibold ? g_font_semibold : ImGui::GetFont();
    const float base = ImGui::GetStyle().FontSizeBase;
    for (int i = 0; i < count; i++)
    {
        const float dy = ((float)i - anim) * row_h;
        if (fabsf(dy) > h * 0.5f + row_h)
            continue;
        const float y = center_y + dy;
        const float dist = fabsf((float)i - anim);
        const float fade = 1.0f - ImClamp((dist - 0.75f) * 0.42f, 0.0f, 0.72f);
        const bool center = dist < 0.5f;
        if (center)
            ImGui::PushFont(semibold, base);
        const ImVec2 tsz = ImGui::CalcTextSize(items[i]);
        const ImU32 col = U32(WithAlpha(center ? g_palette.TextPrimary : g_palette.TextSecondary, fade));
        dl->AddText(ImVec2(ImFloor(r.GetCenter().x - tsz.x * 0.5f), ImFloor(y - tsz.y * 0.5f)),
                    col, items[i]);
        if (center)
            ImGui::PopFont();
    }
    dl->PopClipRect();

    return changed;
}

} // namespace Fluent
