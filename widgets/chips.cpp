// widgets/chips.cpp - Chips / Token 输入实现
#include "im_fluent_internal.h"
#include <string.h>

namespace Fluent {
using namespace Detail;

namespace {

const float kChipPadX = 10.0f;
const float kChipRemoveW = 22.0f;

float ChipHeight()
{
    return ImMax(Sc(24.0f), ImGui::GetTextLineHeight() + Sc(8.0f));
}

void TrimToken(char* s)
{
    char* b = s;
    while (*b == ' ' || *b == '\t' || *b == '\r' || *b == '\n')
        b++;
    if (b != s)
        memmove(s, b, strlen(b) + 1);
    size_t n = strlen(s);
    while (n > 0 && (s[n - 1] == ' ' || s[n - 1] == '\t' || s[n - 1] == '\r' || s[n - 1] == '\n'))
        s[--n] = '\0';
}

bool AddToken(ChipInputState* state, const char* token, size_t len)
{
    if (state->items.Size >= 64)
        return false;
    char buf[64] = {};
    if (len >= sizeof(buf))
        len = sizeof(buf) - 1;
    memcpy(buf, token, len);
    buf[len] = '\0';
    TrimToken(buf);
    if (buf[0] == '\0')
        return false;
    Utf8Truncate(buf);
    ChipItem item;
    ImStrncpy(item.text, buf, sizeof(item.text));
    Utf8Truncate(item.text);
    state->items.push_back(item);
    return true;
}

// 把编辑缓冲里以逗号分隔的完整 token 收进 items, 保留最后一个未完成的片段。返回是否有新增。
bool ConsumeCommas(ChipInputState* state)
{
    char* buf = state->edit;
    bool added = false;
    for (;;)
    {
        char* comma = strchr(buf, ',');
        if (comma == nullptr)
            break;
        if (AddToken(state, buf, (size_t)(comma - buf)))
            added = true;
        memmove(buf, comma + 1, strlen(comma + 1) + 1);
    }
    return added;
}

struct ChipInputCallbackCtx
{
    ChipInputState* state;
    bool changed;
};

// CallbackAlways: 文本更新完之后检查逗号, 立即把逗号前的片段收进 items 并从内部缓冲删掉,
// 仍然保持输入焦点继续输入(不能在 CharFilter 里做, 那时前面排队的字符还没写进 Buf)
int ChipInputCallback(ImGuiInputTextCallbackData* data)
{
    ChipInputCallbackCtx* c = (ChipInputCallbackCtx*)data->UserData;
    if (c == nullptr || c->state == nullptr || data->EventFlag != ImGuiInputTextFlags_CallbackAlways)
        return 0;
    for (;;)
    {
        char* comma = strchr(data->Buf, ',');
        if (comma == nullptr)
            break;
        const int idx = (int)(comma - data->Buf);
        if (AddToken(c->state, data->Buf, (size_t)idx))
            c->changed = true;
        data->DeleteChars(0, idx + 1);
    }
    return 0;
}

} // namespace

float ChipWidth(const char* label, bool removable)
{
    if (label == nullptr) label = "";
    const float tw = ImGui::CalcTextSize(label, nullptr, true).x;
    const float h = ChipHeight();
    return ImMax(h, tw + Sc(kChipPadX) * 2.0f) + (removable ? Sc(kChipRemoveW) : 0.0f);
}

bool Chip(const char* label, bool selected, bool removable, bool* remove_clicked)
{
    if (label == nullptr) label = "";
    if (remove_clicked) *remove_clicked = false;
    const float h = ChipHeight();
    const float tw = ImGui::CalcTextSize(label, nullptr, true).x;
    const float pad_x = Sc(kChipPadX);
    const float body_w = ImMax(h, tw + pad_x * 2.0f);
    const float rem_w = removable ? Sc(kChipRemoveW) : 0.0f;
    const float total_w = body_w + rem_w;

    ImGui::PushID(label);
    const ImVec2 p = ImGui::GetCursorScreenPos();
    const bool body_clicked = ImGui::InvisibleButton("##body", ImVec2(body_w, h), ImGuiButtonFlags_EnableNav);
    const bool body_hovered = ImGui::IsItemHovered();
    const bool body_held = ImGui::IsItemActive();
    const bool body_focused = ImGui::IsItemFocused();
    const ImGuiID body_id = ImGui::GetID("##body");
    bool rem_clicked = false, rem_hovered = false, rem_held = false, rem_focused = false;
    ImGuiID rem_id = 0;
    if (removable)
    {
        ImGui::SameLine(0.0f, 0.0f);
        rem_clicked = ImGui::InvisibleButton("##remove", ImVec2(rem_w, h), ImGuiButtonFlags_EnableNav);
        rem_hovered = ImGui::IsItemHovered();
        rem_held = ImGui::IsItemActive();
        rem_focused = ImGui::IsItemFocused();
        rem_id = ImGui::GetID("##remove");
    }
    ImGui::PopID();

    if (remove_clicked) *remove_clicked = rem_clicked;

    const float ah = EaseAnim(Mix2(body_id, 1), (body_hovered && !body_held) ? 1.0f : 0.0f);
    const float ap = EaseAnim(Mix2(body_id, 2), body_held ? 1.0f : 0.0f);
    const float as = EaseAnim(Mix2(body_id, 3), selected ? 1.0f : 0.0f);
    const float rh = EaseAnim(Mix2(rem_id ? rem_id : body_id, 1), rem_hovered ? 1.0f : 0.0f);

    const ImRect r(p, ImVec2(p.x + total_w, p.y + h));
    const float rounding = h * 0.5f;
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImVec4 off_bg = Mix(Mix(g_palette.ControlFill, g_palette.ControlFillHover, ah), g_palette.ControlFillPressed, ap);
    const ImVec4 bg = Mix(off_bg, Mix(Mix(g_palette.Accent, g_palette.AccentHover, ah), g_palette.AccentPressed, ap), as);
    const ImVec4 border = Mix(g_palette.ControlBorder, WithAlpha(g_palette.Accent, 0.45f), as);
    dl->AddRectFilled(r.Min, r.Max, U32(bg), rounding);
    if (border.w > 0.004f)
        dl->AddRect(r.Min + ImVec2(0.5f, 0.5f), r.Max - ImVec2(0.5f, 0.5f), U32(border), rounding, 0, ImMax(1.0f, Sc(1.0f)));
    if (rem_hovered)
    {
        const ImVec2 c(r.Max.x - rem_w * 0.5f, r.GetCenter().y);
        dl->AddCircleFilled(c, h * 0.34f, U32(Mix(WithAlpha(g_palette.TextPrimary, 0.0f), WithAlpha(g_palette.TextPrimary, 0.18f), rh)), 20);
    }

    const ImVec4 txt = Mix(g_palette.TextPrimary, g_palette.TextOnAccent, as);
    ImGui::PushStyleColor(ImGuiCol_Text, txt);
    dl->PushClipRect(ImVec2(r.Min.x + pad_x, r.Min.y), ImVec2(r.Min.x + body_w - pad_x * 0.5f, r.Max.y), true);
    dl->AddText(ImVec2(r.Min.x + pad_x, r.GetCenter().y - tw * 0.0f - ImGui::GetTextLineHeight() * 0.5f), U32(txt), label);
    dl->PopClipRect();
    ImGui::PopStyleColor();
    if (removable)
    {
        const ImRect xr(ImVec2(r.Min.x + body_w, r.Min.y), r.Max);
        DrawIconGlyph(xr, Icon::Cancel, U32(Mix(txt, g_palette.TextPrimary, 0.15f)), ImGui::GetStyle().FontSizeBase * 0.68f);
    }
    if (body_focused)
        DrawFocusRingAt(ImRect(p, ImVec2(p.x + body_w, p.y + h)), rounding);
    if (rem_focused)
        DrawFocusRingAt(ImRect(ImVec2(p.x + body_w, p.y), r.Max), rounding);
    return body_clicked;
}

bool ChipInput(const char* label, ChipInputState* state, const char* hint)
{
    PreLabel(label);
    if (state == nullptr)
        return false;

    char id_buf[256];
    HiddenId(id_buf, IM_COUNTOF(id_buf), "fluent_chips", label);
    ImGui::PushID(id_buf);

    const float w = ImMax(ImGui::CalcItemWidth(), Sc(180.0f));
    const float gap = Sc(4.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(Sc(6.0f), Sc(4.0f)));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(gap, gap));
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, Sc(g_metrics.CornerRadius));
    ImGui::PushStyleVar(ImGuiStyleVar_ChildBorderSize, ImMax(1.0f, Sc(1.0f)));
    ImGui::PushStyleColor(ImGuiCol_ChildBg, g_palette.ControlFill);
    ImGui::PushStyleColor(ImGuiCol_Border, g_palette.ControlBorder);
    const bool open = ImGui::BeginChild("##chips", ImVec2(w, 0.0f), ImGuiChildFlags_AutoResizeY | ImGuiChildFlags_Borders,
                                        ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoScrollbar);
    if (!open)
    {
        ImGui::EndChild();
        ImGui::PopStyleColor(2);
        ImGui::PopStyleVar(4);
        ImGui::PopID();
        return false;
    }

    bool changed = false;
    const float content_right = ImGui::GetCursorScreenPos().x + ImGui::GetContentRegionAvail().x;
    float last_right = 0.0f;
    bool any = false;
    for (int i = 0; i < state->items.Size; ++i)
    {
        const float cw = ChipWidth(state->items[i].text, true);
        if (any)
        {
            if (last_right + gap + cw <= content_right)
                ImGui::SameLine(0.0f, gap);
        }
        ImGui::PushID(i);
        bool remove = false;
        Chip(state->items[i].text, false, true, &remove);
        ImGui::PopID();
        last_right = ImGui::GetItemRectMax().x;
        any = true;
        if (remove)
        {
            state->items.erase(state->items.begin() + i);
            --i;
            changed = true;
        }
    }

    // 输入行: 剩余空间够就接在最后一个 chip 后面, 否则换行
    float input_w;
    if (any && last_right + gap + Sc(80.0f) <= content_right)
    {
        ImGui::SameLine(0.0f, gap);
        input_w = ImMax(Sc(80.0f), content_right - ImGui::GetCursorScreenPos().x);
    }
    else
    {
        input_w = ImMax(Sc(80.0f), ImGui::GetContentRegionAvail().x);
    }
    ImGui::PushItemWidth(input_w);
    const float chip_h = ChipHeight();
    const float pad_y = ImMax(2.0f, (chip_h - ImGui::GetFontSize()) * 0.5f);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(Sc(6.0f), pad_y));
    ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 0.0f);
    ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0, 0, 0, 0));
    ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, ImVec4(0, 0, 0, 0));
    ImGui::PushStyleColor(ImGuiCol_FrameBgActive, ImVec4(0, 0, 0, 0));
    ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0, 0, 0, 0));
    ChipInputCallbackCtx cbctx{ state, false, };
    const bool edited = ImGui::InputTextWithHint("##edit", hint ? hint : "", state->edit, sizeof(state->edit),
                                                 ImGuiInputTextFlags_EnterReturnsTrue | ImGuiInputTextFlags_CallbackAlways,
                                                 ChipInputCallback, &cbctx);
    const bool active = ImGui::IsItemActive();
    ImGui::PopStyleColor(4);
    ImGui::PopStyleVar(2);
    ImGui::PopItemWidth();
    if (cbctx.changed)
        changed = true;

    if (edited)
    {
        // EnterReturnsTrue 只在回车时返回 true: 把缓冲里剩余内容(含粘贴进来的逗号)切成 token
        char* buf = state->edit;
        char* p = buf;
        while (*p != '\0' && state->items.Size < 64)
        {
            char* comma = strchr(p, ',');
            const size_t len = comma ? (size_t)(comma - p) : strlen(p);
            if (AddToken(state, p, len))
                changed = true;
            if (!comma) break;
            p = comma + 1;
        }
        state->edit[0] = '\0';
    }
    else if (ConsumeCommas(state))
    {
        changed = true;
    }
    if (active && state->edit[0] == '\0' && state->items.Size > 0 &&
        ImGui::IsKeyPressed(ImGuiKey_Backspace, false))
    {
        state->items.resize(state->items.Size - 1);
        changed = true;
    }

    ImGui::EndChild();
    ImGui::PopStyleColor(2);
    ImGui::PopStyleVar(4);
    ImGui::PopID();
    return changed;
}

} // namespace Fluent
