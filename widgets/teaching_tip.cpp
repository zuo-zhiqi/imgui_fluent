// widgets/teaching_tip.cpp - 引导气泡实现
#include "im_fluent_internal.h"
#include <string.h>

namespace Fluent {
using namespace Detail;

bool TeachingTip(const char* id, bool* is_open, const char* title, const char* body,
                 const ImVec2& target_screen_pos, const char* action_label, const char* close_label)
{
    if (is_open == nullptr)
        return false;
    if (title == nullptr) title = "";
    if (body == nullptr) body = "";

    if (id == nullptr) id = "##fluent_tip";
    ImGui::PushID(id);
    const ImGuiID popup_id = ImGui::GetID("##tip_popup");
    const bool was_open = ImGui::IsPopupOpen(popup_id, ImGuiPopupFlags_None);

    if (*is_open && !was_open)
        ImGui::OpenPopup(popup_id);

    const float pad = Sc(16.0f);
    const float title_line = ImGui::GetTextLineHeight();
    const float line_h = title_line * 0.95f;
    const ImGuiViewport* vp = ImGui::GetWindowViewport();
    const ImVec2 work_pos = vp ? vp->WorkPos : ImVec2(0, 0);
    const ImVec2 work_size = vp ? vp->WorkSize : ImVec2(ImGui::GetIO().DisplaySize.x, ImGui::GetIO().DisplaySize.y);
    const float margin = Sc(8.0f);
    const float card_w = ImMin(Sc(320.0f), ImMax(Sc(180.0f), work_size.x - margin * 2.0f));
    const float text_w = card_w - pad * 2.0f;

    const char* lines[16] = {};
    int line_count = body[0] ? WrapTextLines(body, text_w, lines, IM_COUNTOF(lines)) : 0;
    line_count = ImMin(line_count, (int)IM_COUNTOF(lines));
    const bool has_action = action_label && action_label[0];
    const bool has_close_label = close_label && close_label[0];
    const float btn_h = ImMax(Sc(30.0f), title_line + Sc(8.0f));
    const float footer_h = (has_action || has_close_label) ? btn_h + Sc(10.0f) : 0.0f;
    const float card_h = pad * 2.0f + title_line + Sc(6.0f)
                       + (line_count > 0 ? (float)line_count * line_h : 0.0f) + footer_h;

    float x = target_screen_pos.x - card_w * 0.5f;
    x = ImClamp(x, work_pos.x + margin, work_pos.x + work_size.x - margin - card_w);
    float y_below = target_screen_pos.y + Sc(10.0f);
    float y_above = target_screen_pos.y - card_h - Sc(18.0f);
    float y = y_below;
    if (y_below + card_h > work_pos.y + work_size.y - margin)
        y = y_above;
    y = ImClamp(y, work_pos.y + margin, ImMax(work_pos.y + margin, work_pos.y + work_size.y - margin - card_h));

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding, Sc(g_metrics.OverlayCornerRadius));
    ImGui::PushStyleVar(ImGuiStyleVar_PopupBorderSize, ImMax(1.0f, Sc(1.0f)));
    ImGui::PushStyleColor(ImGuiCol_PopupBg, g_palette.CardBackground);
    ImGui::PushStyleColor(ImGuiCol_Border, g_palette.CardBorder);
    bool open = false;
    if (*is_open || was_open)
    {
        // 只在真正会调用 BeginPopupEx 时设置下一个窗口的位置/尺寸: BeginPopupEx 在 popup 未打开时
        // 不会消费 NextWindowData, 若在这里无条件设置, 会泄漏给后面第一个 BeginChild/Begin,
        // 把下一张 Card 摆到 TeachingTip 的位置并锁成 TeachingTip 的尺寸(见回归测试)。
        ImGui::SetNextWindowPos(ImVec2(x, y), ImGuiCond_Always);
        ImGui::SetNextWindowSize(ImVec2(card_w, card_h), ImGuiCond_Always);
        open = ImGui::BeginPopupEx(popup_id, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
                                             ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoFocusOnAppearing |
                                             ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
    }
    bool action_clicked = false;
    if (open && !*is_open)
    {
        // 调用方把 is_open 置 false 时同步关闭 popup(必须在 popup 窗口内调用 CloseCurrentPopup)
        ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }
    else if (open)
    {
        if (ImGui::IsKeyPressed(ImGuiKey_Escape, false))
        {
            *is_open = false;
            ImGui::CloseCurrentPopup();
        }
        if (ClosePopupOnOutsideClick(nullptr))
            *is_open = false;
        const ImVec2 p = ImGui::GetWindowPos();
        const ImRect r(p, ImVec2(p.x + card_w, p.y + card_h));
        ImGui::Dummy(ImVec2(card_w, card_h));
        ImDrawList* dl = ImGui::GetWindowDrawList();
        const float tx = r.Min.x + pad;
        float ty = r.Min.y + pad;

        ImFont* title_font = g_font_semibold ? g_font_semibold : ImGui::GetFont();
        dl->PushClipRect(ImVec2(tx, ty), ImVec2(tx + text_w - Sc(24.0f), ty + title_line + 2.0f), true);
        dl->AddText(title_font, ImGui::GetFontSize(), ImVec2(tx, ty), U32(g_palette.TextPrimary), title);
        dl->PopClipRect();
        ty += title_line + Sc(6.0f);
        for (int i = 0; i < line_count; ++i)
        {
            const char* lb = lines[i];
            const char* le = (i + 1 < line_count) ? lines[i + 1] : body + strlen(body);
            while (le > lb && (le[-1] == '\n' || le[-1] == '\r'))
                le--;
            dl->PushClipRect(ImVec2(tx, ty - 1.0f), ImVec2(tx + text_w, ty + line_h + 1.0f), true);
            dl->AddText(ImVec2(tx, ty), U32(g_palette.TextSecondary), lb, le);
            dl->PopClipRect();
            ty += line_h;
        }

        // 右上角关闭按钮
        {
            const float close_sz = Sc(28.0f);
            const ImVec2 cp(r.Max.x - pad - close_sz, r.Min.y + pad - Sc(2.0f));
            ImGui::SetCursorScreenPos(cp);
            if (ImGui::InvisibleButton("##tip_close", ImVec2(close_sz, close_sz), ImGuiButtonFlags_EnableNav))
            {
                *is_open = false;
                ImGui::CloseCurrentPopup();
            }
            const ImGuiID cid = ImGui::GetID("##tip_close");
            const float ah = EaseAnim(Mix2(cid, 1), (ImGui::IsItemHovered() && !ImGui::IsItemActive()) ? 1.0f : 0.0f);
            const float ap = EaseAnim(Mix2(cid, 2), ImGui::IsItemActive() ? 1.0f : 0.0f);
            const ImRect cr(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
            dl->AddRectFilled(cr.Min, cr.Max, U32(Mix(Mix(ImVec4(0, 0, 0, 0), g_palette.SubtleHover, ah), g_palette.SubtlePressed, ap)),
                              Sc(g_metrics.CornerRadius));
            DrawIconGlyph(cr, Icon::Cancel, U32(g_palette.TextSecondary), ImGui::GetStyle().FontSizeBase * 0.78f);
            if (ImGui::IsItemFocused())
                DrawFocusRingAt(cr, Sc(g_metrics.CornerRadius));
        }

        // 底部按钮靠右排列: [关闭文字按钮] [操作按钮]
        if (has_action || has_close_label)
        {
            const float btn_y = r.Max.y - pad - btn_h;
            float bx = r.Max.x - pad;
            if (has_action)
            {
                const float aw = ImGui::CalcTextSize(action_label).x + Sc(g_metrics.ButtonPadX) * 2.0f + Sc(2.0f);
                bx -= aw;
                ImGui::SetCursorScreenPos(ImVec2(bx, btn_y));
                ImGui::PushID("##tip_action");
                if (ButtonEx(action_label, ButtonVariant::Accent, ImVec2(aw, btn_h)))
                    action_clicked = true;
                ImGui::PopID();
                bx -= Sc(8.0f);
            }
            if (has_close_label)
            {
                const float cw = ImGui::CalcTextSize(close_label).x + Sc(g_metrics.ButtonPadX) * 2.0f + Sc(2.0f);
                bx -= cw;
                ImGui::SetCursorScreenPos(ImVec2(bx, btn_y));
                ImGui::PushID("##tip_close_label");
                if (ButtonEx(close_label, ButtonVariant::Standard, ImVec2(cw, btn_h)))
                {
                    *is_open = false;
                    ImGui::CloseCurrentPopup();
                }
                ImGui::PopID();
            }
        }
        ImGui::EndPopup();
    }
    else if (was_open && *is_open)
    {
        // 被点击外部或 Esc 自动关闭
        *is_open = false;
    }
    ImGui::PopStyleColor(2);
    ImGui::PopStyleVar(3);
    ImGui::PopID();
    return action_clicked;
}

} // namespace Fluent
