// widgets/input_text.cpp - WinUI TextBox 实现
#include "im_fluent_internal.h"

namespace Fluent {
using namespace Detail;

bool InputText(const char* label, char* buf, size_t buf_size, ImGuiInputTextFlags flags)
{
    PreLabel(label);
    // 标签已由 PreLabel 绘制在上方, 用隐藏 id 传给原生控件(否则右侧会重复标签)
    char id_buf[256];
    HiddenId(id_buf, IM_COUNTOF(id_buf), "fluent_input", label);
    const float pad_y = ImMax(4.0f, (Sc(g_metrics.ControlHeight) - ImGui::GetFontSize()) * 0.5f);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(ImGui::GetStyle().FramePadding.x, pad_y));
    const bool changed = ImGui::InputText(id_buf, buf, buf_size, flags);
    ImGui::PopStyleVar();
    DrawFieldUnderline(ImGui::IsItemFocused());
    return changed;
}

bool InputTextMultiline(const char* label, char* buf, size_t buf_size, const ImVec2& size, ImGuiInputTextFlags flags)
{
    PreLabel(label);
    char id_buf[256];
    HiddenId(id_buf, IM_COUNTOF(id_buf), "fluent_minput", label);
    ImVec2 sz = size;
    if (sz.y == 0.0f) sz.y = ImGui::GetFontSize() * 6.0f;
    const bool changed = ImGui::InputTextMultiline(id_buf, buf, buf_size, sz, flags);
    DrawFieldUnderline(ImGui::IsItemFocused());
    return changed;
}

// ---------------------------------------------------------------- 校验态 ----

namespace {

struct LimitData
{
    int limit;
};

int InputLimitCallback(ImGuiInputTextCallbackData* data)
{
    LimitData* ld = (LimitData*)data->UserData;
    if (ld == nullptr || ld->limit <= 0 || data->Buf == nullptr)
        return 0;
    int count = 0, off = 0, cut = -1;
    while (data->Buf[off] != '\0')
    {
        if (count == ld->limit)
        {
            cut = off;
            break;
        }
        const int len = Utf8CharLen(data->Buf + off);
        if (len <= 0) break;
        off += len;
        count++;
    }
    if (cut >= 0)
    {
        if (data->CursorPos > cut) data->CursorPos = cut;
        if (data->SelectionStart > cut) data->SelectionStart = cut;
        if (data->SelectionEnd > cut) data->SelectionEnd = cut;
        data->DeleteChars(cut, data->BufTextLen - cut);
    }
    return 0;
}

int CountChars(const char* s)
{
    int n = 0;
    if (s == nullptr) return 0;
    while (*s != '\0')
    {
        const int len = Utf8CharLen(s);
        if (len <= 0) break;
        s += len;
        ++n;
    }
    return n;
}

void TruncateChars(char* s, int limit)
{
    if (s == nullptr || limit < 0) return;
    int n = 0;
    char* p = s;
    while (*p != '\0')
    {
        const int len = Utf8CharLen(p);
        if (len <= 0) break;
        if (n >= limit)
        {
            *p = '\0';
            return;
        }
        n++;
        p += len;
    }
}

void DrawStatusUnderlineTyped(const ImRect& r, FieldStatus status, bool focused)
{
    const float rad = Sc(g_metrics.CornerRadius);
    ImVec4 col = g_palette.ControlBorderBottom;
    float th = ImMax(1.0f, Sc(1.0f));
    if (status != FieldStatus::None)
    {
        col = FieldStatusColor(status);
        th = ImMax(1.5f, Sc(2.0f));
    }
    else if (focused)
    {
        col = g_palette.Accent;
        th = ImMax(1.5f, Sc(2.0f));
    }
    const float y = r.Max.y - (status != FieldStatus::None || focused ? Sc(2.0f) : 1.0f) + 0.5f;
    ImGui::GetWindowDrawList()->AddLine(ImVec2(r.Min.x + rad, y), ImVec2(r.Max.x - rad, y), U32(col), th);
}

void DrawFieldFooter(FieldStatus status, const char* message, int count, int limit)
{
    const bool has_msg = message != nullptr && message[0] != '\0';
    const bool has_counter = limit > 0;
    if (!has_msg && !has_counter)
        return;
    const float width = ImGui::GetContentRegionAvail().x;
    const float lh = ImGui::GetTextLineHeight();
    const ImVec2 pos = ImGui::GetCursorScreenPos();
    ImGui::Dummy(ImVec2(width, lh + Sc(2.0f)));
    ImDrawList* dl = ImGui::GetWindowDrawList();
    char counter[32] = {};
    float ctw = 0.0f;
    if (has_counter)
    {
        ImFormatString(counter, IM_COUNTOF(counter), "%d/%d", count, limit);
        ctw = ImGui::CalcTextSize(counter).x;
    }
    const float gap = Sc(8.0f);
    if (has_msg)
    {
        dl->PushClipRect(ImVec2(pos.x, pos.y), ImVec2(pos.x + ImMax(0.0f, width - ctw - gap), pos.y + lh + Sc(2.0f)), true);
        dl->AddText(ImVec2(pos.x, pos.y), U32(FieldStatusColor(status)), message);
        dl->PopClipRect();
    }
    if (has_counter)
    {
        const ImVec4 ccol = FieldStatusColor(status);
        dl->AddText(ImVec2(pos.x + width - ctw, pos.y), U32(status == FieldStatus::None ? g_palette.TextSecondary : ccol), counter);
    }
}

} // namespace

ImVec4 FieldStatusColor(FieldStatus status)
{
    switch (status)
    {
    case FieldStatus::Success: return g_palette.Success;
    case FieldStatus::Warning: return g_palette.Warning;
    case FieldStatus::Error:   return g_palette.Error;
    case FieldStatus::None:
    default:                    return g_palette.TextSecondary;
    }
}

void FieldMessage(FieldStatus status, const char* message)
{
    if (message == nullptr || message[0] == '\0')
        return;
    const float width = ImGui::GetContentRegionAvail().x;
    const float lh = ImGui::GetTextLineHeight();
    const ImVec2 pos = ImGui::GetCursorScreenPos();
    ImGui::Dummy(ImVec2(width, lh + Sc(2.0f)));
    ImDrawList* dl = ImGui::GetWindowDrawList();
    dl->PushClipRect(ImVec2(pos.x, pos.y), ImVec2(pos.x + width, pos.y + lh + Sc(2.0f)), true);
    dl->AddText(ImVec2(pos.x, pos.y), U32(FieldStatusColor(status)), message);
    dl->PopClipRect();
}

bool InputTextEx(const char* label, char* buf, size_t buf_size, const InputTextOptions& options)
{
    PreLabel(label);
    if (buf == nullptr || buf_size == 0)
        return false;
    char id_buf[256];
    HiddenId(id_buf, IM_COUNTOF(id_buf), "fluent_iex", label);
    ImGui::PushID(id_buf);

    const float btn_sz = Sc(26.0f);
    int reserved = 0;
    if (options.clear_button) reserved += (int)btn_sz;
    if (options.reveal_password) reserved += (int)btn_sz;
    const float full_w = ImGui::CalcItemWidth();
    if (reserved > 0)
        ImGui::SetNextItemWidth(ImMax(Sc(60.0f), full_w - (float)reserved));

    ImGuiStorage* st = ImGui::GetStateStorage();
    const ImGuiID reveal_key = ImGui::GetID("##reveal");
    bool reveal = st->GetBool(reveal_key, false);
    ImGuiInputTextFlags flags = options.flags;
    if (options.reveal_password && reveal)
        flags &= ~ImGuiInputTextFlags_Password;

    LimitData limit{ options.char_limit };
    if (options.char_limit > 0)
    {
        flags |= ImGuiInputTextFlags_CallbackAlways;
    }
    const size_t before_len = strlen(buf);
    const float pad_y = ImMax(4.0f, (Sc(g_metrics.ControlHeight) - ImGui::GetFontSize()) * 0.5f);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(ImGui::GetStyle().FramePadding.x, pad_y));
    const bool changed_native = ImGui::InputText("##input", buf, buf_size, flags,
                                                 options.char_limit > 0 ? InputLimitCallback : nullptr, &limit);
    ImGui::PopStyleVar();
    const bool focused = ImGui::IsItemFocused();
    const ImVec2 after = ImGui::GetCursorScreenPos();
    const ImRect ir(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
    const ImVec2 after_full(ir.Min.x + full_w, after.y);
    DrawStatusUnderlineTyped(ir, options.status, focused);
    bool truncated = false;
    if (options.char_limit > 0 && CountChars(buf) > options.char_limit)
    {
        TruncateChars(buf, options.char_limit);
        truncated = true;
    }
    const bool changed = changed_native || truncated || strlen(buf) != before_len;

    if (reserved > 0)
    {
        // 按钮排在输入框右侧被 reserve 出来的区域里(不覆盖原生输入框, 否则点击会先被 InputText 吃掉)
        float right = ir.Min.x + full_w;
        const bool show_clear = options.clear_button && buf[0] != '\0';
        if (show_clear)
        {
            const float bx = right - btn_sz;
            right = bx;
            ImGui::SetCursorScreenPos(ImVec2(bx, ir.Min.y + (ir.GetHeight() - btn_sz) * 0.5f));
            if (ImGui::InvisibleButton("##clear", ImVec2(btn_sz, btn_sz), ImGuiButtonFlags_EnableNav))
            {
                buf[0] = '\0';
                // 如果正在编辑, 清空后需要丢掉 InputText 的内部状态
                ImGui::ClearActiveID();
                ImGui::PopID();
                RestoreCursorAfterOverlay(after_full);
                DrawFieldFooter(options.status, options.message, 0, options.char_limit);
                return true;
            }
            const ImGuiID cid = ImGui::GetID("##clear");
            const float ah = EaseAnim(Mix2(cid, 1), (ImGui::IsItemHovered() && !ImGui::IsItemActive()) ? 1.0f : 0.0f);
            const ImRect cr(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
            ImGui::GetWindowDrawList()->AddRectFilled(cr.Min, cr.Max, U32(Mix(ImVec4(0, 0, 0, 0), g_palette.SubtleHover, ah)), Sc(g_metrics.CornerRadius));
            DrawIconGlyph(cr, Icon::Cancel, U32(g_palette.TextSecondary), ImGui::GetStyle().FontSizeBase * 0.72f);
            if (ImGui::IsItemFocused())
                DrawFocusRingAt(cr, Sc(g_metrics.CornerRadius));
        }
        if (options.reveal_password)
        {
            const float bx = right - btn_sz;
            ImGui::SetCursorScreenPos(ImVec2(bx, ir.Min.y + (ir.GetHeight() - btn_sz) * 0.5f));
            if (ImGui::InvisibleButton("##reveal", ImVec2(btn_sz, btn_sz), ImGuiButtonFlags_EnableNav))
            {
                reveal = !reveal;
                st->SetBool(reveal_key, reveal);
            }
            const ImGuiID rid = ImGui::GetID("##reveal");
            const float ah = EaseAnim(Mix2(rid, 1), (ImGui::IsItemHovered() && !ImGui::IsItemActive()) ? 1.0f : 0.0f);
            const ImRect rr(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
            ImGui::GetWindowDrawList()->AddRectFilled(rr.Min, rr.Max, U32(Mix(ImVec4(0, 0, 0, 0), g_palette.SubtleHover, ah)), Sc(g_metrics.CornerRadius));
            DrawIconGlyph(rr, reveal ? Icon::Hide : Icon::View, U32(g_palette.TextSecondary), ImGui::GetStyle().FontSizeBase * 0.78f);
            if (ImGui::IsItemFocused())
                DrawFocusRingAt(rr, Sc(g_metrics.CornerRadius));
        }
        RestoreCursorAfterOverlay(after);
    }

    DrawFieldFooter(options.status, options.message, CountChars(buf), options.char_limit);
    ImGui::PopID();
    return changed;
}

bool InputTextMultilineEx(const char* label, char* buf, size_t buf_size, const ImVec2& size,
                          const InputTextOptions& options)
{
    PreLabel(label);
    if (buf == nullptr || buf_size == 0)
        return false;
    char id_buf[256];
    HiddenId(id_buf, IM_COUNTOF(id_buf), "fluent_miex", label);
    ImGui::PushID(id_buf);
    ImVec2 sz = size;
    if (sz.y == 0.0f) sz.y = ImGui::GetFontSize() * 6.0f;
    ImGuiInputTextFlags flags = options.flags;
    LimitData limit{ options.char_limit };
    if (options.char_limit > 0)
        flags |= ImGuiInputTextFlags_CallbackAlways;
    const size_t before_len = strlen(buf);
    const bool changed_native = ImGui::InputTextMultiline("##input", buf, buf_size, sz, flags,
                                                          options.char_limit > 0 ? InputLimitCallback : nullptr, &limit);
    const bool focused = ImGui::IsItemFocused();
    const ImRect ir(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
    DrawStatusUnderlineTyped(ir, options.status, focused);
    bool truncated = false;
    if (options.char_limit > 0 && CountChars(buf) > options.char_limit)
    {
        TruncateChars(buf, options.char_limit);
        truncated = true;
    }
    DrawFieldFooter(options.status, options.message, CountChars(buf), options.char_limit);
    ImGui::PopID();
    return changed_native || truncated || strlen(buf) != before_len;
}

} // namespace Fluent
