// widgets/pips_pager.cpp - 圆点分页器实现
#include "im_fluent_internal.h"

namespace Fluent {
using namespace Detail;

bool PipsPager(const char* id, int* index, int count, bool vertical, int max_visible)
{
    if (index == nullptr || count <= 0)
        return false;
    *index = ImClamp(*index, 0, count - 1);
    if (id == nullptr) id = "##fluent_pips";
    max_visible = ImClamp(max_visible, 1, 12);
    const int visible = ImMin(count, max_visible);
    const bool windowed = count > visible;
    const int win_start = windowed ? ImClamp(*index - visible / 2, 0, count - visible) : 0;

    ImGui::PushID(id);
    const ImGuiID base = ImGui::GetID("##pips");

    const float pip = Sc(8.0f);
    const float active_len = Sc(20.0f);
    const float gap = Sc(6.0f);
    const float arrow = windowed ? Sc(24.0f) : 0.0f;
    const float thick = Sc(24.0f);

    // 先算几何, 再一次性占位
    float main_len = 0.0f;
    if (windowed) main_len += arrow * 2.0f + gap * 2.0f;
    for (int i = 0; i < visible; ++i)
    {
        main_len += ((win_start + i) == *index) ? active_len : pip;
        if (i + 1 < visible) main_len += gap;
    }
    const ImVec2 size = vertical ? ImVec2(thick, main_len) : ImVec2(main_len, thick);
    const ImVec2 p = ImGui::GetCursorScreenPos();
    const ImRect r(p, ImVec2(p.x + size.x, p.y + size.y));

    const bool clicked = ImGui::InvisibleButton("##hit", size, ImGuiButtonFlags_EnableNav);
    const bool hovered = ImGui::IsItemHovered();
    const bool focused = ImGui::IsItemFocused();
    bool changed = false;
    const ImVec2 mouse = ImGui::GetMousePos();

    // 计算每个可见 pip 的矩形(沿主轴)
    ImRect pip_rects[12];
    ImRect prev_r, next_r;
    float off = 0.0f;
    auto RectAt = [&](float start, float len) -> ImRect
    {
        if (vertical)
        {
            const float x = p.x + (thick - pip) * 0.5f;
            return ImRect(ImVec2(x, p.y + start), ImVec2(x + pip, p.y + start + len));
        }
        const float y = p.y + (thick - pip) * 0.5f;
        return ImRect(ImVec2(p.x + start, y), ImVec2(p.x + start + len, y + pip));
    };
    if (windowed)
    {
        prev_r = vertical ? ImRect(ImVec2(p.x, p.y), ImVec2(p.x + thick, p.y + arrow))
                          : ImRect(ImVec2(p.x, p.y), ImVec2(p.x + arrow, p.y + thick));
        off += arrow + gap;
    }
    int hover_pip = -1;
    for (int i = 0; i < visible; ++i)
    {
        const float len = ((win_start + i) == *index) ? active_len : pip;
        pip_rects[i] = RectAt(off, len);
        if (hovered && pip_rects[i].Contains(mouse))
            hover_pip = win_start + i;
        off += len + gap;
    }
    off -= gap;
    if (windowed)
    {
        next_r = vertical ? ImRect(ImVec2(p.x, p.y + off + gap), ImVec2(p.x + thick, p.y + off + gap + arrow))
                          : ImRect(ImVec2(p.x + off + gap, p.y), ImVec2(p.x + off + gap + arrow, p.y + thick));
    }

    if (clicked && hovered)
    {
        if (windowed && prev_r.Contains(mouse))
        {
            if (*index > 0) { (*index)--; changed = true; }
        }
        else if (windowed && next_r.Contains(mouse))
        {
            if (*index < count - 1) { (*index)++; changed = true; }
        }
        else if (hover_pip >= 0 && hover_pip != *index)
        {
            *index = hover_pip;
            changed = true;
        }
    }
    if (focused)
    {
        const ImGuiKey prev_key = vertical ? ImGuiKey_UpArrow : ImGuiKey_LeftArrow;
        const ImGuiKey next_key = vertical ? ImGuiKey_DownArrow : ImGuiKey_RightArrow;
        ImGui::SetKeyOwner(prev_key, base);
        ImGui::SetKeyOwner(next_key, base);
        ImGui::SetKeyOwner(ImGuiKey_Home, base);
        ImGui::SetKeyOwner(ImGuiKey_End, base);
        int idx = *index;
        if (ImGui::IsKeyPressed(prev_key, true)) idx--;
        if (ImGui::IsKeyPressed(next_key, true)) idx++;
        if (ImGui::IsKeyPressed(ImGuiKey_Home, false)) idx = 0;
        if (ImGui::IsKeyPressed(ImGuiKey_End, false)) idx = count - 1;
        idx = ImClamp(idx, 0, count - 1);
        if (idx != *index) { *index = idx; changed = true; }
    }

    ImDrawList* dl = ImGui::GetWindowDrawList();
    if (windowed)
    {
        const bool prev_active = *index > 0;
        const bool next_active = *index < count - 1;
        const float is = Sc(12.0f);
        const ImRect pr(ImVec2(prev_r.GetCenter().x - is * 0.5f, prev_r.GetCenter().y - is * 0.5f),
                        ImVec2(prev_r.GetCenter().x + is * 0.5f, prev_r.GetCenter().y + is * 0.5f));
        const ImRect nr(ImVec2(next_r.GetCenter().x - is * 0.5f, next_r.GetCenter().y - is * 0.5f),
                        ImVec2(next_r.GetCenter().x + is * 0.5f, next_r.GetCenter().y + is * 0.5f));
        DrawIconGlyph(pr, vertical ? Icon::ChevronUp : Icon::ChevronLeft,
                      U32(prev_active ? g_palette.TextSecondary : g_palette.TextTertiary), ImGui::GetStyle().FontSizeBase * 0.85f);
        DrawIconGlyph(nr, vertical ? Icon::ChevronDown : Icon::ChevronRight,
                      U32(next_active ? g_palette.TextSecondary : g_palette.TextTertiary), ImGui::GetStyle().FontSizeBase * 0.85f);
    }
    for (int i = 0; i < visible; ++i)
    {
        const int gi = win_start + i;
        const bool on = gi == *index;
        const ImRect pr = pip_rects[i];
        const float rad = ImMin(pr.GetWidth(), pr.GetHeight()) * 0.5f;
        const ImU32 col = on ? U32(g_palette.Accent)
                             : U32(gi == hover_pip ? g_palette.TextSecondary : g_palette.TextTertiary);
        dl->AddRectFilled(pr.Min, pr.Max, col, rad);
    }
    if (focused)
        DrawFocusRingAt(r, Sc(g_metrics.CornerRadius));
    ImGui::PopID();
    return changed;
}

} // namespace Fluent
