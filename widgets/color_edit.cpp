// widgets/color_edit.cpp - ColorEdit/ColorPicker Fluent 封装实现
#include "im_fluent_internal.h"

namespace Fluent {
using namespace Detail;

namespace {

// ColorEdit 内部的 R/G/B/A 数值是原生 DragInt/DragFloat: 静止时居中绘制, 双击后的
// 临时输入框却从左侧排版。下面按 ColorEdit4 的布局复算出各分量矩形和内部 ID,
// 再把 FramePadding.x 撑到让编辑文本居中的量。Hex 输入/纯取色器没有居中数值, 不处理。
struct ColorDragLayout
{
    int     components   = 0;
    bool    float_values = false;
    ImGuiID ids[4]       = {};
    ImRect  rects[4];
    char    texts[4][64] = {};
};

ImGuiColorEditFlags MergeColorFlags(ImGuiColorEditFlags flags)
{
    const ImGuiColorEditFlags cfg = ImGui::GetIO().ConfigColorEditFlags;
    if (flags & ImGuiColorEditFlags_NoInputs)
        flags = (flags & ~ImGuiColorEditFlags_DisplayMask_) | ImGuiColorEditFlags_DisplayRGB | ImGuiColorEditFlags_NoOptions;
    if (!(flags & ImGuiColorEditFlags_DisplayMask_))  flags |= cfg & ImGuiColorEditFlags_DisplayMask_;
    if (!(flags & ImGuiColorEditFlags_DataTypeMask_)) flags |= cfg & ImGuiColorEditFlags_DataTypeMask_;
    if (!(flags & ImGuiColorEditFlags_PickerMask_))   flags |= cfg & ImGuiColorEditFlags_PickerMask_;
    if (!(flags & ImGuiColorEditFlags_InputMask_))    flags |= cfg & ImGuiColorEditFlags_InputMask_;
    flags |= cfg & ~(ImGuiColorEditFlags_DisplayMask_ | ImGuiColorEditFlags_DataTypeMask_ |
                     ImGuiColorEditFlags_PickerMask_ | ImGuiColorEditFlags_InputMask_);
    return flags;
}

bool BuildColorDragLayout(const char* id_buf, const float* col, ImGuiColorEditFlags flags, float pad_y, ColorDragLayout& out)
{
    flags = MergeColorFlags(flags);
    if (flags & ImGuiColorEditFlags_NoInputs)
        return false;
    if ((flags & (ImGuiColorEditFlags_DisplayRGB | ImGuiColorEditFlags_DisplayHSV)) == 0)
        return false;

    const bool alpha = (flags & ImGuiColorEditFlags_NoAlpha) == 0;
    out.components = alpha ? 4 : 3;
    out.float_values = (flags & ImGuiColorEditFlags_Float) != 0;

    const ImGuiStyle& style = ImGui::GetStyle();
    const float square_sz = ImGui::GetFontSize() + pad_y * 2.0f;
    const float w_button = (flags & ImGuiColorEditFlags_NoSmallPreview) ? 0.0f : (square_sz + style.ItemInnerSpacing.x);
    const float w_inputs = ImMax(ImGui::CalcItemWidth() - w_button, 1.0f);
    const float w_items = w_inputs - style.ItemInnerSpacing.x * (out.components - 1);
    const float w_per_component = IM_TRUNC(w_items / out.components);

    const bool draw_color_marker = (flags & (ImGuiColorEditFlags_DisplayHSV | ImGuiColorEditFlags_NoColorMarkers)) == 0;
    const bool hide_prefix = draw_color_marker || (w_per_component <= ImGui::CalcTextSize(out.float_values ? "M:0.000" : "M:000").x);
    const int fmt_idx = hide_prefix ? 0 : ((flags & ImGuiColorEditFlags_DisplayHSV) ? 2 : 1);
    static const char* fmt_table_int[3][4] =
    {
        {   "%3d",   "%3d",   "%3d",   "%3d" },
        { "R:%3d", "G:%3d", "B:%3d", "A:%3d" },
        { "H:%3d", "S:%3d", "V:%3d", "A:%3d" }
    };
    static const char* fmt_table_float[3][4] =
    {
        {   "%0.3f",   "%0.3f",   "%0.3f",   "%0.3f" },
        { "R:%0.3f", "G:%0.3f", "B:%0.3f", "A:%0.3f" },
        { "H:%0.3f", "S:%0.3f", "V:%0.3f", "A:%0.3f" }
    };

    float f[4] = { col[0], col[1], col[2], alpha ? col[3] : 1.0f };
    if ((flags & ImGuiColorEditFlags_InputHSV) && (flags & ImGuiColorEditFlags_DisplayRGB))
        ImGui::ColorConvertHSVtoRGB(f[0], f[1], f[2], f[0], f[1], f[2]);
    else if ((flags & ImGuiColorEditFlags_InputRGB) && (flags & ImGuiColorEditFlags_DisplayHSV))
        ImGui::ColorConvertRGBtoHSV(f[0], f[1], f[2], f[0], f[1], f[2]);
    int iv[4] = { IM_F32_TO_INT8_UNBOUND(f[0]), IM_F32_TO_INT8_UNBOUND(f[1]),
                  IM_F32_TO_INT8_UNBOUND(f[2]), IM_F32_TO_INT8_UNBOUND(f[3]) };

    const ImGuiID group_id = ImGui::GetID(id_buf);
    static const char* comp_ids[4] = { "##X", "##Y", "##Z", "##W" };
    const ImVec2 pos = ImGui::GetCursorScreenPos();
    const float start_x = pos.x + ((style.ColorButtonPosition == ImGuiDir_Left) ? w_button : 0.0f);
    float prev_split = 0.0f;
    for (int n = 0; n < out.components; n++)
    {
        const float next_split = IM_TRUNC(w_items * (n + 1) / out.components);
        const float x = start_x + prev_split + style.ItemInnerSpacing.x * n;
        const float w = ImMax(next_split - prev_split, 1.0f);
        out.rects[n] = ImRect(ImVec2(x, pos.y), ImVec2(x + w, pos.y + square_sz));
        out.ids[n] = ImHashStr(comp_ids[n], 0, group_id);
        // 空闲时不跑数值格式化(每帧 4 次 sprintf 没必要), 只有真正激活的那个分量才生成文本
        if (ImGui::TempInputIsActive(out.ids[n]) || EditableFieldActivating(out.ids[n], out.rects[n]))
        {
            const char* fmt = out.float_values ? fmt_table_float[fmt_idx][n] : fmt_table_int[fmt_idx][n];
            FormatNumericText(out.texts[n], sizeof(out.texts[n]),
                              out.float_values ? ImGuiDataType_Float : ImGuiDataType_S32,
                              out.float_values ? (const void*)&f[n] : (const void*)&iv[n], fmt);
        }
        prev_split = next_split;
    }
    return true;
}

float ColorDragPadX(const ColorDragLayout& layout)
{
    const float base_pad_x = ImGui::GetStyle().FramePadding.x;
    for (int n = 0; n < layout.components; n++)
    {
        if (!ImGui::TempInputIsActive(layout.ids[n]) && !EditableFieldActivating(layout.ids[n], layout.rects[n]))
            continue;
        const char* text = layout.texts[n];
        if (const ImGuiInputTextState* state = ImGui::GetInputTextState(layout.ids[n]))
            if (state->TextA.Data != NULL)
                text = state->TextA.Data; // 编辑中按实际输入内容重新对准
        const float text_w = (text && text[0]) ? ImGui::CalcTextSize(text).x : 0.0f;
        return ImMax(base_pad_x, (layout.rects[n].GetWidth() - text_w) * 0.5f);
    }
    return base_pad_x;
}

void PushColorEditPadding(const char* id_buf, const float* col, ImGuiColorEditFlags flags, float pad_y)
{
    float pad_x = ImGui::GetStyle().FramePadding.x;
    ColorDragLayout layout;
    if (BuildColorDragLayout(id_buf, col, flags, pad_y, layout))
        pad_x = ColorDragPadX(layout);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(pad_x, pad_y));
}

} // namespace

bool ColorEdit3(const char* label, float col[3], ImGuiColorEditFlags flags)
{
    PreLabel(label);
    char id_buf[256];
    HiddenId(id_buf, IM_COUNTOF(id_buf), "fluent_cedit3", label);
    const float pad_y = ImMax(4.0f, (Sc(g_metrics.ControlHeight) - ImGui::GetFontSize()) * 0.5f);
    PushColorEditPadding(id_buf, col, flags | ImGuiColorEditFlags_NoAlpha, pad_y);
    const bool changed = ImGui::ColorEdit3(id_buf, col, flags);
    ImGui::PopStyleVar();
    DrawFieldUnderline(ImGui::IsItemFocused());
    return changed;
}

bool ColorEdit4(const char* label, float col[4], ImGuiColorEditFlags flags)
{
    PreLabel(label);
    char id_buf[256];
    HiddenId(id_buf, IM_COUNTOF(id_buf), "fluent_cedit4", label);
    const float pad_y = ImMax(4.0f, (Sc(g_metrics.ControlHeight) - ImGui::GetFontSize()) * 0.5f);
    PushColorEditPadding(id_buf, col, flags, pad_y);
    const bool changed = ImGui::ColorEdit4(id_buf, col, flags);
    ImGui::PopStyleVar();
    DrawFieldUnderline(ImGui::IsItemFocused());
    return changed;
}

bool ColorPicker3(const char* label, float col[3], ImGuiColorEditFlags flags)
{
    PreLabel(label);
    char id_buf[256];
    HiddenId(id_buf, IM_COUNTOF(id_buf), "fluent_cpick3", label);
    return ImGui::ColorPicker3(id_buf, col, flags);
}

bool ColorPicker4(const char* label, float col[4], ImGuiColorEditFlags flags, const float* ref_col)
{
    PreLabel(label);
    char id_buf[256];
    HiddenId(id_buf, IM_COUNTOF(id_buf), "fluent_cpick4", label);
    return ImGui::ColorPicker4(id_buf, col, flags, ref_col);
}

} // namespace Fluent
