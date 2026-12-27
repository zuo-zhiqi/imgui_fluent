// widgets/message_bar.cpp - 贴边消息条: 队列状态 + 自绘卡片
#include "im_fluent_internal.h"
#include <string.h>

namespace Fluent {
using namespace Detail;

namespace {

ImVec4 BarVariantColor(ToastVariant v)
{
    switch (v)
    {
    case ToastVariant::Success: return g_palette.Success;
    case ToastVariant::Warning: return g_palette.Warning;
    case ToastVariant::Error:   return g_palette.Error;
    default:                    return g_palette.Info;
    }
}

ImWchar BarGlyph(ToastVariant v)
{
    switch (v)
    {
    case ToastVariant::Success: return Icon::CheckMark;
    case ToastVariant::Warning: return Icon::Warning;
    case ToastVariant::Error:   return Icon::ErrorBadge;
    default:                    return Icon::Info;
    }
}

void DrawGlyph(const ImVec2& center, ImWchar glyph, float size, ImU32 col)
{
    DrawIconGlyph(ImRect(ImVec2(center.x - size * 0.5f, center.y - size * 0.5f),
                         ImVec2(center.x + size * 0.5f, center.y + size * 0.5f)),
                  glyph, col, size);
}

void SlideOffset(MessageBarPosition pos, float k, float* dx, float* dy)
{
    *dx = 0.0f;
    *dy = 0.0f;
    const float s = (1.0f - k) * Sc(22.0f);
    switch (pos)
    {
    case MessageBarPosition::TopLeft:     *dx = -s; *dy = -s * 0.7f; break;
    case MessageBarPosition::TopCenter:                    *dy = -s; break;
    case MessageBarPosition::TopRight:    *dx =  s; *dy = -s * 0.7f; break;
    case MessageBarPosition::CenterLeft:  *dx = -s; break;
    case MessageBarPosition::CenterRight: *dx =  s; break;
    case MessageBarPosition::BottomLeft:  *dx = -s; *dy =  s * 0.7f; break;
    case MessageBarPosition::BottomCenter:                 *dy =  s; break;
    case MessageBarPosition::BottomRight: *dx =  s; *dy =  s * 0.7f; break;
    }
}

} // namespace

ImGuiID MessageBarManager::Show(const char* title, const char* body, ToastVariant variant,
                                MessageBarPosition position, float duration)
{
    return ShowEx(title, body, variant, position, duration, nullptr, nullptr);
}

ImGuiID MessageBarManager::ShowEx(const char* title, const char* body, ToastVariant variant,
                                  MessageBarPosition position, float duration,
                                  const char* action_label, const char* dedup_key, ImWchar glyph)
{
    SyncContext();
    static ImGuiID s_seq = 0;
    if (dedup_key && dedup_key[0] != '\0')
    {
        for (int i = 0; i < Items.Size; ++i)
        {
            if (!Items[i].closing && strcmp(Items[i].dedup_key, dedup_key) == 0)
            {
                MessageBarEntry e = Items[i];
                Items.erase(&Items[i]);
                ImStrncpy(e.title, title ? title : "", IM_COUNTOF(e.title));
                ImStrncpy(e.body, body ? body : "", IM_COUNTOF(e.body));
                ImStrncpy(e.action_label, action_label ? action_label : "", IM_COUNTOF(e.action_label));
                Utf8Truncate(e.title);
                Utf8Truncate(e.body);
                Utf8Truncate(e.action_label);
                e.variant = variant;
                e.position = position;
                e.icon_glyph = glyph;
                e.remain = duration;
                e.closing = false;
                e.hovered = false;
                if (e.anim < 0.35f) e.anim = 0.35f;
                Items.push_back(e);
                return e.id;
            }
        }
    }
    MessageBarEntry e;
    memset(&e, 0, sizeof(e));
    e.id = ++s_seq;
    ImStrncpy(e.title, title ? title : "", IM_COUNTOF(e.title));
    ImStrncpy(e.body, body ? body : "", IM_COUNTOF(e.body));
    ImStrncpy(e.action_label, action_label ? action_label : "", IM_COUNTOF(e.action_label));
    ImStrncpy(e.dedup_key, dedup_key ? dedup_key : "", IM_COUNTOF(e.dedup_key));
    Utf8Truncate(e.title);
    Utf8Truncate(e.body);
    Utf8Truncate(e.action_label);
    Utf8Truncate(e.dedup_key);
    e.variant = variant;
    e.position = position;
    e.icon_glyph = glyph;
    e.remain = duration;
    Items.push_back(e);

    int live = 0;
    for (int i = 0; i < Items.Size; i++)
        if (!Items[i].closing)
            live++;
    for (int i = 0; i < Items.Size && live > max_visible; i++)
        if (!Items[i].closing)
        {
            Items[i].closing = true;
            live--;
        }
    return e.id;
}

void MessageBarManager::Dismiss(ImGuiID id)
{
    for (int i = 0; i < Items.Size; i++)
        if (id == 0 || Items[i].id == id)
            Items[i].closing = true;
}

void MessageBarManager::Clear() { Items.clear(); }
int  MessageBarManager::Count() const { return Items.Size; }
void MessageBarManager::SetMaxVisible(int n) { max_visible = ImMax(1, n); }

void MessageBarManager::SyncContext()
{
    ImGuiContext* current = ImGui::GetCurrentContext();
    if (ctx != current)
    {
        Items.clear();
        ctx = current;
    }
}

ImGuiID MessageBarManager::Render(float top_inset, ImGuiID* out_action)
{
    SyncContext();
    if (out_action) *out_action = 0;
    if (Items.empty())
        return 0;

    const float dt = ImClamp(ImGui::GetIO().DeltaTime, 0.0f, 0.1f);
    for (int i = 0; i < Items.Size; )
    {
        MessageBarEntry& e = Items[i];
        if (!e.closing && e.remain >= 0.0f && !e.hovered)
        {
            e.remain -= dt;
            if (e.remain <= 0.0f)
                e.closing = true;
        }
        EaseTo(e.anim, e.closing ? 0.0f : 1.0f, e.closing ? 16.0f : 20.0f, dt);
        if (e.closing && e.anim <= 0.0f)
        {
            Items.erase(&Items[i]);
            continue;
        }
        i++;
    }
    if (Items.empty())
        return 0;

    const ImGuiViewport* vp = ImGui::GetMainViewport();
    const float margin = Sc(16.0f);
    top_inset = ImMax(0.0f, top_inset);
    const float area_y = vp->WorkPos.y + top_inset;
    const float area_h = ImMax(0.0f, vp->WorkSize.y - top_inset);
    const float card_w = ImMin(Sc(g_metrics.ToastWidth), ImMax(Sc(160.0f), vp->WorkSize.x - margin * 2.0f));
    const float pad = Sc(12.0f);
    const float strip_w = ImMax(2.0f, Sc(3.0f));
    const float icon_w = Sc(20.0f);
    const float close_w = Sc(28.0f);
    const float gap_x = Sc(8.0f);
    const float text_w = card_w - pad * 2.0f - strip_w - icon_w - gap_x - close_w;
    const float stack_gap = Sc(8.0f);
    ImFont* title_font = g_font_semibold ? g_font_semibold : ImGui::GetFont();
    ImFont* body_font = g_font_regular ? g_font_regular : ImGui::GetFont();
    const float base = ImGui::GetStyle().FontSizeBase;
    float stack[8] = {};
    ImGuiID clicked_id = 0;

    for (int i = 0; i < Items.Size; i++)
    {
        MessageBarEntry& e = Items[i];
        if (e.closing && e.anim <= 0.0f)
            continue;

        ImGui::PushFont(title_font, base);
        const float title_lh = ImGui::GetTextLineHeight();
        const char* tl[8] = {};
        int t_lines = WrapTextLines(e.title, text_w, tl, 8);
        t_lines = ImMin(t_lines, (int)IM_COUNTOF(tl));
        ImGui::PopFont();

        ImGui::PushFont(body_font, base);
        const float body_lh = ImGui::GetTextLineHeight();
        const char* bl[16] = {};
        int b_lines = WrapTextLines(e.body, text_w, bl, 16);
        b_lines = ImMin(b_lines, (int)IM_COUNTOF(bl));
        ImGui::PopFont();

        const float content_h = (float)t_lines * title_lh + (float)b_lines * body_lh +
                                (t_lines > 0 && b_lines > 0 ? Sc(2.0f) : 0.0f);
        const bool has_action = e.action_label[0] != '\0';
        const float action_h = has_action ? Sc(28.0f) + Sc(6.0f) : 0.0f;
        const float card_h = pad * 2.0f + content_h + action_h;

        const int slot = (int)e.position;
        float x;
        switch (e.position)
        {
        case MessageBarPosition::TopLeft:
        case MessageBarPosition::CenterLeft:
        case MessageBarPosition::BottomLeft:
            x = vp->WorkPos.x + margin;
            break;
        case MessageBarPosition::TopRight:
        case MessageBarPosition::CenterRight:
        case MessageBarPosition::BottomRight:
            x = vp->WorkPos.x + vp->WorkSize.x - margin - card_w;
            break;
        default:
            x = vp->WorkPos.x + (vp->WorkSize.x - card_w) * 0.5f;
            break;
        }

        float y;
        switch (e.position)
        {
        case MessageBarPosition::BottomLeft:
        case MessageBarPosition::BottomCenter:
        case MessageBarPosition::BottomRight:
            y = vp->WorkPos.y + vp->WorkSize.y - margin - stack[slot] - card_h;
            break;
        case MessageBarPosition::CenterLeft:
        case MessageBarPosition::CenterRight:
            y = area_y + (area_h - card_h) * 0.5f + stack[slot];
            break;
        default:
            y = area_y + margin + stack[slot];
            break;
        }
        stack[slot] += card_h + stack_gap;

        const float a = e.anim;
        float sx, sy;
        SlideOffset(e.position, a, &sx, &sy);
        const ImVec2 pos(x + sx, y + sy);
        const ImRect r(pos, pos + ImVec2(card_w, card_h));

        char win_name[64];
        ImFormatString(win_name, IM_COUNTOF(win_name), "fluent_msgbar_%08X", (unsigned)e.id);

        ImGui::SetNextWindowPos(pos, ImGuiCond_Always);
        ImGui::SetNextWindowSize(ImVec2(card_w, card_h), ImGuiCond_Always);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
        ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
        ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0, 0, 0, 0));
        const ImGuiWindowFlags flags =
            ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
            ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoSavedSettings |
            ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoDocking;
        const bool open = ImGui::Begin(win_name, NULL, flags);

        ImDrawList* dl = ImGui::GetWindowDrawList();
        const float rounding = Sc(g_metrics.OverlayCornerRadius);
        const ImU32 bg = U32(WithAlpha(g_palette.CardBackground, a));
        const ImU32 border = U32(WithAlpha(g_palette.CardBorder, a));
        dl->AddRectFilled(r.Min, r.Max, bg, rounding);
        dl->AddRect(r.Min + ImVec2(0.5f, 0.5f), r.Max - ImVec2(0.5f, 0.5f), border, rounding, 0,
                    ImMax(1.0f, Sc(1.0f)));

        const ImU32 strip_col = U32(WithAlpha(BarVariantColor(e.variant), a));
        dl->AddRectFilled(r.Min, ImVec2(r.Min.x + strip_w * 2.0f, r.Max.y), strip_col, rounding,
                          ImDrawFlags_RoundCornersLeft);
        dl->AddRectFilled(ImVec2(r.Min.x + strip_w, r.Min.y), ImVec2(r.Min.x + strip_w * 2.0f, r.Max.y),
                          strip_col, rounding, ImDrawFlags_RoundCornersRight);

        const float text_x = r.Min.x + strip_w + pad + icon_w + gap_x;
        DrawGlyph(ImVec2(r.Min.x + strip_w + pad + icon_w * 0.5f,
                         r.Min.y + pad + title_lh * 0.5f),
                  e.icon_glyph != 0 ? e.icon_glyph : BarGlyph(e.variant), base * 0.95f, strip_col);

        ImGui::PushFont(title_font, base);
        for (int k = 0; k < t_lines; k++)
        {
            const char* b = tl[k];
            const char* en = (k + 1 < t_lines) ? tl[k + 1] : e.title + strlen(e.title);
            while (en > b && (en[-1] == '\n' || en[-1] == ' '))
                en--;
            dl->AddText(ImGui::GetFont(), ImGui::GetFontSize(),
                        ImVec2(text_x, r.Min.y + pad + k * title_lh),
                        U32(WithAlpha(g_palette.TextPrimary, a)), b, en);
        }
        ImGui::PopFont();

        if (b_lines > 0)
        {
            ImGui::PushFont(body_font, base);
            const float y0 = r.Min.y + pad + t_lines * title_lh + (t_lines > 0 ? Sc(2.0f) : 0.0f);
            for (int k = 0; k < b_lines; k++)
            {
                const char* b = bl[k];
                const char* en = (k + 1 < b_lines) ? bl[k + 1] : e.body + strlen(e.body);
                while (en > b && (en[-1] == '\n' || en[-1] == ' '))
                    en--;
                dl->AddText(ImGui::GetFont(), ImGui::GetFontSize(),
                            ImVec2(text_x, y0 + k * body_lh),
                            U32(WithAlpha(g_palette.TextSecondary, a)), b, en);
            }
            ImGui::PopFont();
        }

        if (open)
        {
            ImGui::SetCursorScreenPos(r.Min);
            const bool card_hit = ImGui::InvisibleButton("##bar_hit", r.GetSize(), ImGuiButtonFlags_EnableNav | ImGuiButtonFlags_AllowOverlap);
            e.hovered = ImGui::IsItemHovered();

            ImGui::SetCursorScreenPos(ImVec2(r.Max.x - close_w - Sc(4.0f), r.Min.y + Sc(6.0f)));
            const bool close_hit = IconButton(Icon::Cancel, NULL, ImVec2(close_w, close_w));

            bool action_hit = false;
            if (has_action)
            {
                const float ah = Sc(28.0f);
                const float aw = ImMin(text_w, ImGui::CalcTextSize(e.action_label).x + Sc(22.0f));
                const float ay = r.Min.y + pad + content_h + Sc(6.0f);
                ImGui::SetCursorScreenPos(ImVec2(text_x, ay));
                action_hit = ImGui::InvisibleButton("##bar_action", ImVec2(aw, ah), ImGuiButtonFlags_EnableNav);
                const ImGuiID aid = ImGui::GetID("##bar_action");
                const float aah = EaseAnim(Mix2(aid, 1), (ImGui::IsItemHovered() && !ImGui::IsItemActive()) ? 1.0f : 0.0f);
                const float aap = EaseAnim(Mix2(aid, 2), ImGui::IsItemActive() ? 1.0f : 0.0f);
                const ImRect ar(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
                const float br = Sc(g_metrics.CornerRadius);
                const ImVec4 abg = Mix(Mix(WithAlpha(BarVariantColor(e.variant), 0.10f), WithAlpha(BarVariantColor(e.variant), 0.20f), aah),
                                       WithAlpha(BarVariantColor(e.variant), 0.30f), aap);
                dl->AddRectFilled(ar.Min, ar.Max, U32(WithAlpha(abg, abg.w * a)), br);
                dl->AddRect(ar.Min + ImVec2(0.5f, 0.5f), ar.Max - ImVec2(0.5f, 0.5f),
                            U32(WithAlpha(BarVariantColor(e.variant), 0.45f * a)), br, 0, ImMax(1.0f, Sc(1.0f)));
                const ImVec2 atsz = ImGui::CalcTextSize(e.action_label);
                dl->AddText(ImVec2(ar.GetCenter().x - atsz.x * 0.5f, ar.GetCenter().y - atsz.y * 0.5f),
                            U32(WithAlpha(g_palette.TextPrimary, a)), e.action_label);
                if (ImGui::IsItemFocused())
                    DrawFocusRingAt(ar, br);
            }

            if (action_hit)
            {
                if (out_action) *out_action = e.id;
                clicked_id = e.id;
                e.closing = true;
            }
            else if (close_hit || (card_hit && !close_hit))
            {
                e.closing = true;
                clicked_id = e.id;
            }
        }
        else
        {
            e.hovered = false;
        }

        ImGui::End();
        ImGui::PopStyleColor();
        ImGui::PopStyleVar(2);
    }
    return clicked_id;
}

MessageBarManager& MessageBars()
{
    static MessageBarManager s_bars;
    return s_bars;
}

ImGuiID ShowMessageBar(const char* title, const char* body, ToastVariant variant,
                       MessageBarPosition position, float duration)
{
    return MessageBars().Show(title, body, variant, position, duration);
}

ImGuiID ShowMessageBarEx(const char* title, const char* body, ToastVariant variant,
                         MessageBarPosition position, float duration, const char* action_label,
                         const char* dedup_key, ImWchar glyph)
{
    return MessageBars().ShowEx(title, body, variant, position, duration, action_label, dedup_key, glyph);
}

} // namespace Fluent
