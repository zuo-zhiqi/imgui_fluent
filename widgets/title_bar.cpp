// widgets/title_bar.cpp - 自绘标题栏的绘制部分
#include "im_fluent_internal.h"

namespace Fluent {
using namespace Detail;

// Win11 标题栏度量(逻辑像素): 整条高 32, 按钮 46x32 且关闭键贴右边缘
static const float   kBarH_L     = 32.0f;
static const float   kBtnW_L     = 46.0f;
static const float   kSidePad_L  = 12.0f;
static const float   kGlyph_L    = 10.0f;
static const ImVec4  kCloseHover (0xC4 / 255.0f, 0x2B / 255.0f, 0x1C / 255.0f, 1.0f);
static const ImVec4  kClosePress (0xC5 / 255.0f, 0x0F / 255.0f, 0x1C / 255.0f, 1.0f);

static TitleBarHits s_hits = {};
static int          s_hits_frame = -1;
static bool         s_maximized = false;

float TitleBarHeight()
{
    const ImGuiViewport* vp = ImGui::GetMainViewport();
    return kBarH_L * (vp ? vp->DpiScale : 1.0f);
}

void TitleBarSetMaximized(bool maximized) { s_maximized = maximized; }
bool TitleBarIsMaximized() { return s_maximized; }

bool TitleBarGetHits(TitleBarHits* out)
{
    // 窗口消息可能早于 ImGui 上下文建立(创建窗口时)或晚于它销毁, 这里先挡住
    if (out == nullptr || ImGui::GetCurrentContext() == nullptr)
        return false;
    if (!s_hits.valid)
        return false;
    // 只认本帧或上一帧的矩形: 标题栏被撤掉后, 旧矩形不该继续吞掉点击
    if (ImGui::GetFrameCount() - s_hits_frame > 1)
        return false;
    *out = s_hits;
    return true;
}

// 整高扁平按钮: 悬停叠一层半透明底色, 关闭键悬停转红并用白色字形。
// 没有图标字体时退化成矢量线条, 保证标题栏始终可用。
static bool CaptionButton(const char* id, const ImVec2& mn, const ImVec2& mx, ImWchar glyph,
                          bool close_style, float dpi)
{
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImGuiID iid = ImGui::GetID(id);
    ImGui::SetCursorScreenPos(mn);
    ImGui::InvisibleButton(id, ImVec2(mx.x - mn.x, mx.y - mn.y));
    const bool hovered = ImGui::IsItemHovered();
    const bool held    = hovered && ImGui::IsItemActive();
    const bool clicked = ImGui::IsItemClicked(ImGuiMouseButton_Left);

    const float t = EaseAnim(iid, (hovered || held) ? 1.0f : 0.0f);
    const ImVec4 hover_col = close_style ? kCloseHover : g_palette.SubtleHover;
    const ImVec4 press_col = close_style ? kClosePress : g_palette.SubtlePressed;
    const ImVec4 fill = Mix(Mix(ImVec4(0, 0, 0, 0), hover_col, t), press_col, held ? 1.0f : 0.0f);
    if (fill.w > 0.004f)
        dl->AddRectFilled(mn, mx, U32(fill));

    const ImVec2 c((mn.x + mx.x) * 0.5f, (mn.y + mx.y) * 0.5f);
    const ImVec4 white(1, 1, 1, 1);
    const ImVec4 gc = Mix(g_palette.TextPrimary, white, close_style ? t : 0.0f);
    const float line = ImMax(1.0f, dpi);

    if (glyph != 0 && g_icon_font)
    {
        char g[8];
        EncodeUtf8(glyph, g);
        // PushFont 的字号是"未缩放基准字号", DPI 缩放由 ImGui 的 FontScaleDpi 统一乘;
        // 这里不能再乘一次 dpi, 否则高分屏上标题栏图标会变成 dpi 倍大小。
        ImGui::PushFont(g_icon_font, kGlyph_L);
        const ImVec2 ts = ImGui::CalcTextSize(g, nullptr, true);
        ImGui::PushStyleColor(ImGuiCol_Text, U32(gc));
        ImGui::RenderText(ImVec2(c.x - ts.x * 0.5f, c.y - ts.y * 0.5f), g, nullptr, true);
        ImGui::PopStyleColor();
        ImGui::PopFont();
        return clicked;
    }

    const float r = kGlyph_L * dpi * 0.5f;
    if (glyph == Icon::ChromeMinimize)
    {
        dl->AddLine(ImVec2(c.x - r, c.y), ImVec2(c.x + r, c.y), U32(gc), line);
    }
    else if (glyph == Icon::ChromeClose)
    {
        dl->AddLine(ImVec2(c.x - r, c.y - r), ImVec2(c.x + r, c.y + r), U32(gc), line);
        dl->AddLine(ImVec2(c.x + r, c.y - r), ImVec2(c.x - r, c.y + r), U32(gc), line);
    }
    else if (glyph == Icon::ChromeMaximize || glyph == Icon::ChromeRestore)
    {
        const float inset = dpi;
        dl->AddRect(ImVec2(c.x - r + inset, c.y - r + inset), ImVec2(c.x + r, c.y + r - inset),
                    U32(gc), 0.0f, 0, line);
        if (glyph == Icon::ChromeRestore) // 还原: 再叠一个左上偏移的方框
            dl->AddRect(ImVec2(c.x - r, c.y - r), ImVec2(c.x + r - 2.0f * inset, c.y + r - 2.0f * inset),
                        U32(gc), 0.0f, 0, line);
    }
    return clicked;
}

void TitleBar(const TitleBarConfig& cfg, TitleBarEvents* out_events)
{
    if (out_events != nullptr)
        *out_events = TitleBarEvents();

    const ImGuiViewport* vp = ImGui::GetMainViewport();
    const float dpi = vp ? vp->DpiScale : 1.0f;
    const float h = kBarH_L * dpi;
    const ImVec2 mn(vp ? vp->Pos.x : 0.0f, vp ? vp->Pos.y : 0.0f);
    const ImVec2 mx(mn.x + (vp ? vp->Size.x : 0.0f), mn.y + h);

    ImGui::SetNextWindowPos(mn, ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(mx.x - mn.x, h), ImGuiCond_Always);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
    const ImGuiWindowFlags flags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoBringToFrontOnFocus |
        ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse |
        ImGuiWindowFlags_NoNavFocus;
    const bool open = ImGui::Begin("##fluent_title_bar", nullptr, flags);

    // 矩形先算好并公布: Begin 返回 false 只表示内容可以跳过, 平台层的命中测试照样要用
    s_hits.valid   = true;
    s_hits.bar_min = mn;
    s_hits.bar_max = mx;
    s_hits_frame   = ImGui::GetFrameCount();

    const float btn_w = kBtnW_L * dpi;
    float x = mx.x;
    ImVec2 close_mn = mx, close_mx = mx;
    ImVec2 max_mn = mx, max_mx = mx;
    ImVec2 min_mn = mx, min_mx = mx;
    if (cfg.show_close)
    {
        close_mx = ImVec2(x, mx.y); close_mn = ImVec2(x - btn_w, mn.y); x = close_mn.x;
    }
    if (cfg.show_maximize)
    {
        max_mx = ImVec2(x, mx.y); max_mn = ImVec2(x - btn_w, mn.y); x = max_mn.x;
    }
    if (cfg.show_minimize)
    {
        min_mx = ImVec2(x, mx.y); min_mn = ImVec2(x - btn_w, mn.y); x = min_mn.x;
    }
    s_hits.min_min = min_mn;   s_hits.min_max = min_mx;
    s_hits.max_min = max_mn;   s_hits.max_max = max_mx;
    s_hits.close_min = close_mn; s_hits.close_max = close_mx;

    if (open)
    {
        if (cfg.title != nullptr || cfg.icon != 0)
        {
            float tx = mn.x + kSidePad_L * dpi;
            if (cfg.icon != 0 && g_icon_font)
            {
                char g[8];
                EncodeUtf8(cfg.icon, g);
                // 同上: 16.0f 是逻辑字号, 不能预先乘 dpi
                ImGui::PushFont(g_icon_font, 16.0f);
                const ImVec2 ts = ImGui::CalcTextSize(g, nullptr, true);
                ImGui::PushStyleColor(ImGuiCol_Text, U32(g_palette.TextPrimary));
                ImGui::RenderText(ImVec2(tx, mn.y + (h - ts.y) * 0.5f), g, nullptr, true);
                ImGui::PopStyleColor();
                ImGui::PopFont();
                tx += 16.0f * dpi + 10.0f * dpi;
            }
            if (cfg.title != nullptr)
            {
                PushText(TextVariant::Caption);
                const ImVec2 ts = ImGui::CalcTextSize(cfg.title, nullptr, true);
                ImGui::PushStyleColor(ImGuiCol_Text, U32(g_palette.TextPrimary));
                ImGui::RenderText(ImVec2(tx, mn.y + (h - ts.y) * 0.5f), cfg.title, nullptr, true);
                ImGui::PopStyleColor();
                PopText();
            }
        }

        TitleBarEvents ev;
        if (cfg.show_minimize)
            ev.minimize = CaptionButton("min", min_mn, min_mx, Icon::ChromeMinimize, false, dpi);
        if (cfg.show_maximize)
            ev.toggle_maximize = CaptionButton(s_maximized ? "restore" : "max", max_mn, max_mx,
                                               s_maximized ? Icon::ChromeRestore : Icon::ChromeMaximize,
                                               false, dpi);
        if (cfg.show_close)
            ev.close = CaptionButton("close", close_mn, close_mx, Icon::ChromeClose, true, dpi);
        if (out_events != nullptr)
            *out_events = ev;
    }

    ImGui::End();
    ImGui::PopStyleVar(3);
}

} // namespace Fluent
