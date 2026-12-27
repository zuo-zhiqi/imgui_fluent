// widgets/input_number.cpp - 数值输入 / NumberBox 实现
#include "im_fluent_internal.h"
#include <string.h>

namespace Fluent {
using namespace Detail;

static const ImWchar kGlyphChevronUp   = Icon::ChevronUp;
static const ImWchar kGlyphChevronDown = Icon::ChevronDown;

bool InputInt(const char* label, int* v, int step, int step_fast, ImGuiInputTextFlags flags)
{
    PreLabel(label);
    char id_buf[256];
    HiddenId(id_buf, IM_COUNTOF(id_buf), "fluent_inum", label);
    const float pad_y = ImMax(4.0f, (Sc(g_metrics.ControlHeight) - ImGui::GetFontSize()) * 0.5f);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(ImGui::GetStyle().FramePadding.x, pad_y));
    const bool changed = ImGui::InputInt(id_buf, v, step, step_fast, flags);
    ImGui::PopStyleVar();
    DrawFieldUnderline(ImGui::IsItemFocused());
    return changed;
}

bool InputFloat(const char* label, float* v, float step, float step_fast, const char* fmt, ImGuiInputTextFlags flags)
{
    PreLabel(label);
    char id_buf[256];
    HiddenId(id_buf, IM_COUNTOF(id_buf), "fluent_iflt", label);
    const float pad_y = ImMax(4.0f, (Sc(g_metrics.ControlHeight) - ImGui::GetFontSize()) * 0.5f);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(ImGui::GetStyle().FramePadding.x, pad_y));
    const bool changed = ImGui::InputFloat(id_buf, v, step, step_fast, fmt, flags);
    ImGui::PopStyleVar();
    DrawFieldUnderline(ImGui::IsItemFocused());
    return changed;
}

bool InputDouble(const char* label, double* v, double step, double step_fast, const char* fmt, ImGuiInputTextFlags flags)
{
    PreLabel(label);
    char id_buf[256];
    HiddenId(id_buf, IM_COUNTOF(id_buf), "fluent_idbl", label);
    const float pad_y = ImMax(4.0f, (Sc(g_metrics.ControlHeight) - ImGui::GetFontSize()) * 0.5f);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(ImGui::GetStyle().FramePadding.x, pad_y));
    const bool changed = ImGui::InputDouble(id_buf, v, step, step_fast, fmt, flags);
    ImGui::PopStyleVar();
    DrawFieldUnderline(ImGui::IsItemFocused());
    return changed;
}

// 按住连发: 首次立即触发, 停顿 KeyRepeatDelay 后按 KeyRepeatRate 连续触发
static bool StepRepeat(ImGuiID id, bool held)
{
    ImGuiStorage* st = ImGui::GetStateStorage();
    const float t = (float)ImGui::GetTime();
    const ImGuiIO& io = ImGui::GetIO();
    const float t0 = st->GetFloat(id + 1, 0.0f);
    const float tn = st->GetFloat(id + 2, 0.0f);
    if (!held)
    {
        if (t0 != 0.0f) { st->SetFloat(id + 1, 0.0f); st->SetFloat(id + 2, 0.0f); }
        return false;
    }
    if (t0 == 0.0f) { st->SetFloat(id + 1, t); st->SetFloat(id + 2, t); return true; }
    if (t - t0 < io.KeyRepeatDelay)
        return false;
    if (t - tn >= io.KeyRepeatRate) { st->SetFloat(id + 2, t); return true; }
    return false;
}

// 通用 NumberBox 布局: [输入框] [上/下按钮列]
static bool NumberBoxCore(const char* label, double* v, double step, double v_min, double v_max,
                          bool is_int, const char* fmt, FieldStatus status, const char* message)
{
    PreLabel(label);
    char id_buf[256];
    HiddenId(id_buf, IM_COUNTOF(id_buf), "fluent_numbox", label);

    const float h = Sc(g_metrics.ControlHeight);
    const float btn_w = Sc(34.0f);
    const float w = ImMax(ImGui::CalcItemWidth(), Sc(150.0f));
    const float pad_y = ImMax(4.0f, (h - ImGui::GetFontSize()) * 0.5f);

    bool changed = false;
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(ImGui::GetStyle().FramePadding.x, pad_y));
    ImGui::SetNextItemWidth(w - btn_w - Sc(2.0f));
    if (is_int)
    {
        int iv = (int)*v;
        // 不用 EnterReturnsTrue: 它只在回车时返回 true, 失焦/Tab 会让刚输入的值悄悄丢掉。
        // 这里在每次内容变化时写回(含编辑过程中), 失焦时值已经在 *v 里了。
        if (ImGui::InputInt(id_buf, &iv, 0, 0))
        {
            *v = iv;
            changed = true;
        }
    }
    else
    {
        float fv = (float)*v;
        if (ImGui::InputFloat(id_buf, &fv, 0.0f, 0.0f, fmt, ImGuiInputTextFlags_CharsDecimal))
        {
            *v = fv;
            changed = true;
        }
    }
    ImGui::PopStyleVar();

    const bool field_focused = ImGui::IsItemFocused();
    const ImVec2 fp = ImGui::GetItemRectMin(), fm = ImGui::GetItemRectMax();

    // 右侧上下按钮列(1.93 无 RepeatButton, 用 InvisibleButton + StepRepeat)
    ImGui::SameLine(0, 0);
    ImGui::BeginGroup(); // 两个按钮成组, 整体与输入框同行
    ImGui::PushID(id_buf); // 同一窗口内多个 NumberBox 的按钮 id 需要区分
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0.0f, 0.0f));
    const float half = h * 0.5f;
    bool up_fire = false, dn_fire = false;
    ImDrawList* dl = ImGui::GetWindowDrawList();
    for (int i = 0; i < 2; i++)
    {
        char lbl[32];
        const ImWchar glyph_id = (i == 0) ? kGlyphChevronUp : kGlyphChevronDown;
        EncodeUtf8(glyph_id, lbl);
        strcat(lbl, i == 0 ? "##up" : "##dn");
        const float glyph_size = ImGui::GetStyle().FontSizeBase * 0.70f;

        const bool step_pressed = ImGui::InvisibleButton(lbl, ImVec2(btn_w, half - 1.0f), ImGuiButtonFlags_EnableNav);
        const bool hovered = ImGui::IsItemHovered();
        const bool held = ImGui::IsItemActive();
        const ImRect r(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
        dl->AddRectFilled(r.Min, r.Max,
            U32(Mix(Mix(ImVec4(0, 0, 0, 0), g_palette.SubtleHover, hovered ? 1.0f : 0.0f), g_palette.SubtlePressed, held ? 1.0f : 0.0f)));
        DrawIconGlyph(r, glyph_id, U32(g_palette.TextSecondary), glyph_size);

        const bool fire = step_pressed || StepRepeat(ImGui::GetID(lbl), held);
        if (i == 0) up_fire = fire; else dn_fire = fire;
    }
    ImGui::PopStyleVar();
    ImGui::PopID();
    ImGui::EndGroup();

    if (up_fire) { *v += step; changed = true; }
    if (dn_fire) { *v -= step; changed = true; }
    if (changed)
    {
        if (v_max > v_min)
            *v = ImClamp(*v, v_min, v_max);
        if (is_int)
            *v = (double)(int)(*v + (*v >= 0.0 ? 0.5 : -0.5));
    }

    // 分隔线 + 整体底线/聚焦强调线
    const float right = fm.x + btn_w + Sc(2.0f);
    dl->AddLine(ImVec2(fm.x + Sc(1.0f), fm.y - h), ImVec2(fm.x + Sc(1.0f), fm.y), U32(g_palette.ControlBorder), ImMax(1.0f, Sc(1.0f)));
    dl->AddLine(ImVec2(fm.x + Sc(2.0f), fm.y - half), ImVec2(right, fm.y - half), U32(g_palette.ControlBorder), ImMax(1.0f, Sc(1.0f)));
    const float cr = Sc(g_metrics.CornerRadius);
    if (status != FieldStatus::None)
    {
        dl->AddLine(ImVec2(fp.x + cr, fm.y - Sc(2.0f) + 0.5f), ImVec2(right - cr, fm.y - Sc(2.0f) + 0.5f),
                    U32(FieldStatusColor(status)), ImMax(1.5f, Sc(2.0f)));
    }
    else
    {
        dl->AddLine(ImVec2(fp.x + cr, fm.y - 1.0f), ImVec2(right - cr, fm.y - 1.0f), U32(g_palette.ControlBorderBottom), ImMax(1.0f, Sc(1.0f)));
        if (field_focused)
            dl->AddLine(ImVec2(fp.x + cr, fm.y - Sc(2.0f) + 0.5f), ImVec2(right - cr, fm.y - Sc(2.0f) + 0.5f),
                        U32(g_palette.Accent), ImMax(1.5f, Sc(2.0f)));
    }
    FieldMessage(status, message);
    return changed;
}

bool NumberFloat(const char* label, float* v, float step, float v_min, float v_max, const char* fmt,
                 FieldStatus status, const char* message)
{
    double dv = *v;
    const bool changed = NumberBoxCore(label, &dv, step, v_min, v_max, false, fmt, status, message);
    if (changed) *v = (float)dv;
    return changed;
}

bool NumberInt(const char* label, int* v, int step, int v_min, int v_max,
               FieldStatus status, const char* message)
{
    double dv = *v;
    const bool changed = NumberBoxCore(label, &dv, step, v_min, v_max, true, "%d", status, message);
    if (changed) *v = (int)dv;
    return changed;
}

} // namespace Fluent
