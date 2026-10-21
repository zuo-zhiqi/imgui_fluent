// widgets/toast.cpp - Toast 队列: 状态推进 + 自绘卡片
#include "im_fluent_internal.h"
#include <string.h>

namespace Fluent {
using namespace Detail;

// ---------------------------------------------------------------- 断行 ----
// 自己断行而不是交给 ImGui 换行, 这样卡片高度与文字排布用的是同一份行数和同一个
// 行高, 不会出现"算少一行把字裁掉"的情况。断行单位: 拉丁词 / 单个宽字符 / 空格。
static int Utf8Len(unsigned char c)
{
    if (c >= 0xF0) return 4;
    if (c >= 0xE0) return 3;
    if (c >= 0xC0) return 2;
    return 1;
}

static bool IsWideLead(unsigned char c) { return c >= 0x80; }

// 返回行数(至少 1), 并把每行起点写进 out_starts(超出 max_out 的行只计数不记录)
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

        const char* line_start = s;
        const char* line_end = s;      // 已确认能放进本行的位置
        float used = 0.0f;

        while (*s != '\0' && *s != '\n')
        {
            const char* unit = s;
            if (IsWideLead((unsigned char)*s))
                s += Utf8Len((unsigned char)*s);
            else
                while (*s != '\0' && *s != '\n' && !IsWideLead((unsigned char)*s))
                    s++;
            if (*s == ' ')
                s++;                   // 词尾空格并入本单元

            const float w = ImGui::CalcTextSize(unit, s).x;
            if (used > 0.0f && used + w > wrap_w)
                break;                 // 放不下, 该单元留给下一行
            used += w;
            line_end = s;
        }

        if (line_end == line_start)
        {
            // 单个单元就宽过一行(如无空格的长串/超长 CJK): 按码点强断, 保证有进展
            float w2 = 0.0f;
            const char* cut = line_start;
            while (*cut != '\0' && *cut != '\n')
            {
                const char* next = cut + Utf8Len((unsigned char)*cut);
                w2 += ImGui::CalcTextSize(cut, next).x;
                if (w2 > wrap_w && cut > line_start)
                    break;
                cut = next;
            }
            line_end = s = cut;
        }
        else if (*s == '\n')
        {
            s++;
        }
        while (line_end > line_start && line_end[-1] == ' ')
            line_end--;               // 行尾空格不占位
    }
    return lines;
}
} // namespace Detail

// -------------------------------------------------------------- 队列 ----

ImGuiID ToastManager::Show(const char* title, const char* body, ToastVariant variant, float duration)
{
    static ImGuiID s_seq = 0;
    ToastEntry e;
    memset(&e, 0, sizeof(e));
    e.id = ++s_seq;
    ImStrncpy(e.title, title ? title : "", IM_COUNTOF(e.title));
    ImStrncpy(e.body, body ? body : "", IM_COUNTOF(e.body));
    e.variant = variant;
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

ImGuiID ToastManager::Render(const ImVec2& anchor)
{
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
        const char* tl[8]; const char* bl[16];
        int t_lines = WrapTextLines(e.title, text_w, tl, 8);
        int b_lines = WrapTextLines(e.body,  text_w, bl, 16);
        ImGui::PopFont();
        if (t_lines < 1) t_lines = 1;

        const float card_h = pad_y * 2.0f + t_lines * line_h
                           + (b_lines > 0 ? (float)b_lines * line_h : 0.0f);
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
            ImGui::InvisibleButton("##fluent_toast_hit", r.Max - r.Min, ImGuiButtonFlags_EnableNav);
            const bool card_hit = ImGui::IsItemClicked(ImGuiMouseButton_Left);
            e.hovered = ImGui::IsItemHovered();

            ImGui::SetCursorScreenPos(ImVec2(r.Max.x - close_w, r.Min.y + Sc(4.0f)));
            const bool close_hit = IconButton(Icon::Cancel, NULL, ImVec2(close_w, close_w));

            const ImVec2 tpos(r.Min.x + pad_x + strip_w, r.Min.y + pad_y);
            ImGui::PushFont(body_font, body_size);
            const ImU32 c_title = U32(WithAlpha(Mix(g_palette.TextSecondary, VariantColor(e.variant), 0.85f), a));
            for (int k = 0; k < t_lines; k++)
            {
                const char* b = tl[k];
                const char* en = (k + 1 < t_lines) ? tl[k + 1] : e.title + strlen(e.title);
                // 行尾可能停在换行符上, AddText 会画出控制字符, 手动收缩
                while (en > b && (en[-1] == '\n' || en[-1] == ' ')) en--;
                dl->AddText(ImGui::GetFont(), ImGui::GetFontSize(), ImVec2(tpos.x, tpos.y + k * ImGui::GetTextLineHeight()), c_title, b, en);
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
                    dl->AddText(ImGui::GetFont(), ImGui::GetFontSize(), ImVec2(tpos.x, y0 + k * ImGui::GetTextLineHeight()), c_body, b, en);
                }
            }
            ImGui::PopFont();

            if (card_hit && !close_hit)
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

} // namespace Fluent
