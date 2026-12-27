// widgets/toast.cpp - Toast 队列: 状态推进 + 自绘卡片
#include "im_fluent_internal.h"
#include <string.h>

namespace Fluent {
using namespace Detail;

// ---------------------------------------------------------------- 断行 ----
// 自己断行而不是交给 ImGui 换行, 这样卡片高度与文字排布用的是同一份行数和同一个
// 行高, 不会出现"算少一行把字裁掉"的情况。断行单位: 拉丁词 / 单个宽字符, 词尾空格
// 并入当前单元; 空行(\n\n / 行首 \n)是合法输入, 绝不能卡在同一个字节上。
//
// 返回实际总行数(至少 1), 并把每行起点写进 out_starts(超出 max_out 的行只计数不记录)。
// 注意调用方绘制时要把返回值 clamp 到自己的数组容量。
namespace Detail {
int WrapTextLines(const char* text, float wrap_w, const char** out_starts, int max_out)
{
    if (!text || text[0] == '\0')
        return 0;

    int lines = 0;
    const char* s = text;
    while (*s != '\0')
    {
        if (lines < max_out && out_starts)
            out_starts[lines] = s;
        lines++;

        if (*s == '\n')
        {
            s++; // 空行: 直接进入下一行
            continue;
        }

        float used = 0.0f;
        while (*s != '\0' && *s != '\n')
        {
            const char* unit = s;
            const char* unit_text_end;
            if ((unsigned char)*s >= 0x80)
            {
                s += Utf8CharLen(s);
                unit_text_end = s;
            }
            else
            {
                // 拉丁词: 一直取到空白 / 宽字符 / 换行; 不把空格吞进单词内部
                while (*s != '\0' && *s != '\n' && *s != ' ' && (unsigned char)*s < 0x80)
                    s++;
                unit_text_end = s;
            }
            while (*s == ' ')
                s++;                   // 词尾空格并入本单元, 使两端对齐更自然

            const float w = ImGui::CalcTextSize(unit, s).x;
            if (used > 0.0f && used + w > wrap_w)
            {
                s = unit;              // 放不下: 回退到单元起点, 整个单元留给下一行
                break;
            }
            if (used == 0.0f && w > wrap_w && unit_text_end > unit)
            {
                // 单个单元就宽过一行(如无空格的长串/超长 CJK): 按码点强断, 保证有进展
                const char* cut = unit;
                float acc = 0.0f;
                while (cut < unit_text_end)
                {
                    const char* next = cut + Utf8CharLen(cut);
                    if (next > unit_text_end)
                        next = unit_text_end;
                    const float cw = ImGui::CalcTextSize(cut, next).x;
                    if (cut > unit && acc + cw > wrap_w)
                        break;
                    acc += cw;
                    cut = next;
                }
                s = cut;
                if (s == unit) // 兜底: 至少吃掉一个码点, 防止零宽字符死循环
                    s = unit + Utf8CharLen(unit);
                if (s > unit_text_end)
                    s = unit_text_end;
                break;
            }
            used += w;
            if (*s == '\n')
                break;
            // 宽度为 0 或负的极端排版参数下仍保证前进
            if (s == unit)
                s += Utf8CharLen(unit);
        }
        if (*s == '\n')
            s++;                       // 消费行尾换行, 下一行从它后面开始
    }
    return lines;
}
} // namespace Detail

void ToastManager::SyncContext()
{
    ImGuiContext* current = ImGui::GetCurrentContext();
    if (ctx != current)
    {
        Items.clear();
        ctx = current;
    }
}

// -------------------------------------------------------------- 队列 ----

ImGuiID ToastManager::Show(const char* title, const char* body, ToastVariant variant, float duration)
{
    return ShowEx(title, body, variant, duration, nullptr, nullptr);
}

ImGuiID ToastManager::ShowEx(const char* title, const char* body, ToastVariant variant, float duration,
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
                ToastEntry e = Items[i];
                Items.erase(&Items[i]);
                ImStrncpy(e.title, title ? title : "", IM_COUNTOF(e.title));
                ImStrncpy(e.body, body ? body : "", IM_COUNTOF(e.body));
                ImStrncpy(e.action_label, action_label ? action_label : "", IM_COUNTOF(e.action_label));
                Utf8Truncate(e.title);
                Utf8Truncate(e.body);
                Utf8Truncate(e.action_label);
                e.variant = variant;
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
    ToastEntry e;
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
    e.icon_glyph = glyph;
    e.remain = duration;
    e.anim = 0.0f;
    Items.push_back(e);

    // 超出可见上限时最旧的先退出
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

void ToastManager::Dismiss(ImGuiID id)
{
    for (int i = 0; i < Items.Size; i++)
        if (id == 0 || Items[i].id == id)
            Items[i].closing = true;
}

void ToastManager::Clear() { Items.clear(); }
int  ToastManager::Count() const { return Items.Size; }
void ToastManager::SetMaxVisible(int n) { max_visible = ImMax(1, n); }

// -------------------------------------------------------------- 渲染 ----

static ImVec4 VariantColor(ToastVariant v)
{
    switch (v)
    {
    case ToastVariant::Success: return g_palette.Success;
    case ToastVariant::Warning: return g_palette.Warning;
    case ToastVariant::Error:   return g_palette.Error;
    default:                    return g_palette.Info;
    }
}

ImGuiID ToastManager::Render(const ImVec2& anchor, ImGuiID* out_action)
{
    SyncContext();
    if (out_action) *out_action = 0;
    if (Items.empty())
        return 0;

    const float dt = ImClamp(ImGui::GetIO().DeltaTime, 0.0f, 0.1f);
    for (int i = 0; i < Items.Size; )
    {
        ToastEntry& e = Items[i];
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

    const ImGuiViewport* vp = ImGui::GetMainViewport();
    const float card_w = Sc(g_metrics.ToastWidth);
    const float right  = (anchor.x >= 0.0f) ? vp->WorkPos.x + anchor.x + card_w
                                           : vp->WorkPos.x + vp->WorkSize.x + anchor.x;
    float cur_y = (anchor.y >= 0.0f) ? vp->WorkPos.y + anchor.y
                                     : vp->WorkPos.y + vp->WorkSize.y + anchor.y;

    const float pad_x = Sc(14.0f), pad_y = Sc(10.0f);
    const float close_w = Sc(30.0f);
    const float strip_w = ImMax(2.0f, Sc(3.0f));
    const float text_w = card_w - pad_x * 2.0f - strip_w - close_w;
    const float gap = Sc(8.0f);
    ImFont* body_font = Detail::g_font_regular ? Detail::g_font_regular : ImGui::GetFont();
    const float body_size = ImGui::GetStyle().FontSizeBase;
    ImGuiID clicked_id = 0;

    // 最新的贴角, 往上堆
    for (int i = Items.Size - 1; i >= 0; i--)
    {
        ToastEntry& e = Items[i];
        const float a = e.anim;
        char win_name[64];
        ImFormatString(win_name, IM_COUNTOF(win_name), "fluent_toast_%08X", (unsigned)e.id);

        // 字体压栈后才能用当前字体量行高/宽度
        ImGui::PushFont(body_font, body_size);
        const float line_h = ImGui::GetTextLineHeight();
        const float icon_extra = e.icon_glyph != 0 ? Sc(20.0f) + Sc(8.0f) : 0.0f;
        const float entry_text_w = ImMax(Sc(40.0f), text_w - icon_extra);
        const char* tl[8] = {};
        const char* bl[16] = {};
        int t_lines = WrapTextLines(e.title, entry_text_w, tl, 8);
        int b_lines = WrapTextLines(e.body,  entry_text_w, bl, 16);
        t_lines = ImMin(t_lines, (int)IM_COUNTOF(tl));
        b_lines = ImMin(b_lines, (int)IM_COUNTOF(bl));
        ImGui::PopFont();

        const bool has_action = e.action_label[0] != '\0';
        const float action_h = has_action ? Sc(28.0f) + Sc(6.0f) : 0.0f;
        const float card_h = pad_y * 2.0f + t_lines * line_h
                           + (b_lines > 0 ? (float)b_lines * line_h : 0.0f) + action_h;
        const ImVec2 pos(right - card_w + (1.0f - a) * Sc(28.0f), cur_y - card_h);
        cur_y -= card_h + gap;

        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
        ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0, 0, 0, 0));
        // 不能加 NoBringToFrontOnFocus: 那个标记在 ImGui 里是"建窗口时 push_front 到 g.Windows",
        // 而 g.Windows 是从后往前画的, 结果等于把气泡压到主窗口底下(看不见但仍在队列里)。
        // 不抢键盘焦点靠的是 NoFocusOnAppearing。
        const ImGuiWindowFlags flags =
            ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
            ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoSavedSettings |
            ImGuiWindowFlags_NoFocusOnAppearing |
            ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoDocking;
        ImGui::SetNextWindowPos(pos, ImGuiCond_Always);
        ImGui::SetNextWindowSize(ImVec2(card_w, card_h), ImGuiCond_Always);
        // 工作区右上角留白处不参与停靠, 弹层也不该被主窗口的内边距影响
        ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
        const bool open = ImGui::Begin(win_name, NULL, flags);

        ImDrawList* dl = ImGui::GetWindowDrawList();
        const ImRect r(pos, pos + ImVec2(card_w, card_h));
        const float rounding = Sc(g_metrics.OverlayCornerRadius);
        dl->AddRectFilled(r.Min, r.Max, U32(Mix(ImVec4(0, 0, 0, 0), g_palette.CardBackground, a)), rounding);
        dl->AddRect(r.Min + ImVec2(0.5f, 0.5f), r.Max - ImVec2(0.5f, 0.5f),
                    U32(Mix(ImVec4(0, 0, 0, 0), g_palette.CardBorder, a)), rounding, 0, ImMax(1.0f, Sc(1.0f)));
        // 强调条: 左半边跟卡片圆角, 右半边补平, 否则会从圆角里戳出去
        const ImU32 strip_col = U32(WithAlpha(VariantColor(e.variant), a));
        dl->AddRectFilled(r.Min, ImVec2(r.Min.x + strip_w * 2.0f, r.Max.y), strip_col, rounding, ImDrawFlags_RoundCornersLeft);
        dl->AddRectFilled(ImVec2(r.Min.x + strip_w, r.Min.y), ImVec2(r.Min.x + strip_w * 2.0f, r.Max.y), strip_col, rounding, ImDrawFlags_RoundCornersRight);

        if (open)
        {
            // 整卡命中区: 点任意处即"激活"这条通知并让它退出
            ImGui::SetCursorScreenPos(r.Min);
            const bool card_hit = ImGui::InvisibleButton("##fluent_toast_hit", r.Max - r.Min, ImGuiButtonFlags_EnableNav | ImGuiButtonFlags_AllowOverlap);
            e.hovered = ImGui::IsItemHovered();

            ImGui::SetCursorScreenPos(ImVec2(r.Max.x - close_w, r.Min.y + Sc(4.0f)));
            const bool close_hit = IconButton(Icon::Cancel, NULL, ImVec2(close_w, close_w));

            const ImVec2 tpos(r.Min.x + pad_x + strip_w, r.Min.y + pad_y);
            if (e.icon_glyph != 0)
            {
                const float is = Sc(20.0f);
                DrawIconGlyph(ImRect(ImVec2(tpos.x, tpos.y - Sc(2.0f)), ImVec2(tpos.x + is, tpos.y - Sc(2.0f) + is)),
                              e.icon_glyph, U32(WithAlpha(VariantColor(e.variant), a)), ImGui::GetStyle().FontSizeBase * 1.05f);
            }
            const float text_x = tpos.x + icon_extra;
            ImGui::PushFont(body_font, body_size);
            const ImU32 c_title = U32(WithAlpha(Mix(g_palette.TextSecondary, VariantColor(e.variant), 0.85f), a));
            for (int k = 0; k < t_lines; k++)
            {
                const char* b = tl[k];
                const char* en = (k + 1 < t_lines) ? tl[k + 1] : e.title + strlen(e.title);
                // 行尾可能停在换行符上, AddText 会画出控制字符, 手动收缩
                while (en > b && (en[-1] == '\n' || en[-1] == ' ')) en--;
                dl->AddText(ImGui::GetFont(), ImGui::GetFontSize(), ImVec2(text_x, tpos.y + k * ImGui::GetTextLineHeight()), c_title, b, en);
            }
            if (b_lines > 0)
            {
                const ImU32 c_body = U32(WithAlpha(Mix(g_palette.TextSecondary, g_palette.TextPrimary, 0.35f), a));
                const float y0 = tpos.y + t_lines * ImGui::GetTextLineHeight();
                const char* end = e.body + strlen(e.body);
                for (int k = 0; k < b_lines; k++)
                {
                    const char* b = bl[k];
                    const char* en = (k + 1 < b_lines) ? bl[k + 1] : end;
                    while (en > b && (en[-1] == '\n' || en[-1] == ' ')) en--;
                    dl->AddText(ImGui::GetFont(), ImGui::GetFontSize(), ImVec2(text_x, y0 + k * ImGui::GetTextLineHeight()), c_body, b, en);
                }
            }
            ImGui::PopFont();

            bool action_hit = false;
            if (has_action)
            {
                const float ah = Sc(28.0f);
                const float aw = ImMin(text_w, ImGui::CalcTextSize(e.action_label).x + Sc(22.0f));
                const float ay = r.Max.y - pad_y - ah;
                const float body_bottom = tpos.y + t_lines * ImGui::GetTextLineHeight()
                                        + (b_lines > 0 ? b_lines * ImGui::GetTextLineHeight() : 0.0f);
                const float btn_y = ImMax(ay, body_bottom + Sc(6.0f));
                ImGui::SetCursorScreenPos(ImVec2(text_x, btn_y));
                action_hit = ImGui::InvisibleButton("##toast_action", ImVec2(aw, ah), ImGuiButtonFlags_EnableNav);
                const ImGuiID aid = ImGui::GetID("##toast_action");
                const float aah = EaseAnim(Mix2(aid, 1), (ImGui::IsItemHovered() && !ImGui::IsItemActive()) ? 1.0f : 0.0f);
                const float aap = EaseAnim(Mix2(aid, 2), ImGui::IsItemActive() ? 1.0f : 0.0f);
                const ImRect ar(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
                const float br = Sc(g_metrics.CornerRadius);
                const ImVec4 bg = Mix(Mix(WithAlpha(VariantColor(e.variant), 0.10f), WithAlpha(VariantColor(e.variant), 0.20f), aah),
                                      WithAlpha(VariantColor(e.variant), 0.30f), aap);
                dl->AddRectFilled(ar.Min, ar.Max, U32(WithAlpha(bg, bg.w * a)), br);
                dl->AddRect(ar.Min + ImVec2(0.5f, 0.5f), ar.Max - ImVec2(0.5f, 0.5f),
                            U32(WithAlpha(VariantColor(e.variant), 0.45f * a)), br, 0, ImMax(1.0f, Sc(1.0f)));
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
            else if (card_hit && !close_hit)
            {
                clicked_id = e.id;
                e.closing = true;
            }
            if (close_hit)
                e.closing = true;
        }
        else
        {
            e.hovered = false;
        }
        ImGui::End();
        ImGui::PopStyleVar(2);
        ImGui::PopStyleColor();
    }
    return clicked_id;
}

// ------------------------------------------------------------ 全局入口 ----

ToastManager& Toasts()
{
    static ToastManager s_toasts;
    return s_toasts;
}

ImGuiID ShowToast(const char* title, const char* body, ToastVariant variant, float duration)
{
    return Toasts().Show(title, body, variant, duration);
}

ImGuiID ShowToastEx(const char* title, const char* body, ToastVariant variant, float duration,
                    const char* action_label, const char* dedup_key, ImWchar glyph)
{
    return Toasts().ShowEx(title, body, variant, duration, action_label, dedup_key, glyph);
}

} // namespace Fluent
