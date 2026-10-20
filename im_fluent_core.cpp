// im_fluent_core.cpp - 全局状态、共享辅助实现、主题安装、字体加载
#include "im_fluent_internal.h"

namespace Fluent {

Palette g_palette;
Metrics g_metrics;

namespace Detail {

float   g_font_base     = 16.0f;
ImFont* g_font_regular  = nullptr;
ImFont* g_font_semibold = nullptr;
ImFont* g_icon_font     = nullptr;

ImVec4 WithAlpha(const ImVec4& c, float a) { ImVec4 r = c; r.w = a; return r; }

ImVec4 Mix(const ImVec4& a, const ImVec4& b, float t)
{
    if (t <= 0.0f) return a;
    if (t >= 1.0f) return b;
    // 按"目标色覆盖源色"的 alpha 合成方式插值，避免半透明色互相稀释
    const float aw = ImLerp(a.w, b.w, t);
    if (aw <= 0.0f) return a;
    ImVec4 r;
    r.x = ImLerp(a.x * a.w, b.x * b.w, t) / aw;
    r.y = ImLerp(a.y * a.w, b.y * b.w, t) / aw;
    r.z = ImLerp(a.z * a.w, b.z * b.w, t) / aw;
    r.w = aw;
    return r;
}

float Luminance(const ImVec4& c) { return c.x * 0.2126f + c.y * 0.7152f + c.z * 0.0722f; }

// 双通道 ID 混合，给同一控件的多条动画通道分配互不冲突的存储键
ImGuiID Mix2(ImGuiID a, ImGuiID b) { const ImGuiID arr[2] = { a, b }; return ImHashData(arr, 2 * sizeof(ImGuiID)); }

// ------------------------------------------------------------ 动画状态表 ----
// 每条动画通道(某个控件的某个状态量)占一项。原先这些值挂在 ImGui::GetStateStorage()
// 上: 那里只增不减, 窗口活多久就涨多久, 而且每条通道要占两个存储项(值 + 时间戳)。
// 现在由本表统一持有: 条目数有硬上限, 空闲通道按时间回收, 内存因此有界。
float AnimationStore::Ease(ImGuiID key, float target, float rate, float now)
{
    // 换了 ImGui 上下文, 旧键全部作废(GetID 派生自上下文内的窗口与 ID 栈)。
    // 只比指针不够: 销毁后重建很可能拿回同一块内存, 指针看不出来。同一上下文里时间只会
    // 往前走, 所以"时间倒退"是第二个信号。两条都不成立的极端情况(新上下文的时间线正好
    // 接在旧的后面)最多多留一条旧通道, 最多影响一次淡入的起点, kIdleExpire 内会被回收。
    if (ctx != ImGui::GetCurrentContext() || now < last_now)
    {
        ctx = ImGui::GetCurrentContext();
        Slots.resize(0);
        next_prune = 0.0f;
    }
    last_now = now;

    AnimSlot* slot = nullptr;
    for (AnimSlot& e : Slots)
        if (e.Key == key) { slot = &e; break; }

    if (slot == nullptr)
    {
        if (Slots.size() >= kMaxSlots)
        {
            Prune(now);
            if (Slots.size() >= kMaxSlots)
            {
                // 剪完仍满: 淘汰最久没被刷新的一条, 保证表不会继续长大
                int oldest = 0;
                for (int n = 1; n < Slots.size(); ++n)
                    if (Slots[n].Last < Slots[oldest].Last)
                        oldest = n;
                Slots.erase(&Slots[oldest]);
            }
        }
        AnimSlot e; e.Key = key; e.Value = target; e.Last = now;
        Slots.push_back(e);
        return target; // 新通道没有历史, 直接落在目标上(与旧实现一致, 避免开机时全场淡入)
    }

    const float dt = ImMax(now - slot->Last, 0.0f);
    slot->Last = now;
    slot->Value += (target - slot->Value) * (1.0f - expf(-dt * rate));
    if (fabsf(target - slot->Value) < 0.004f)
        slot->Value = target;

    if (now >= next_prune)
        Prune(now);
    return slot->Value;
}

void AnimationStore::Prune(float now)
{
    next_prune = now + kPruneInterval;
    for (int n = Slots.size() - 1; n >= 0; --n)
        if (now - Slots[n].Last > kIdleExpire)
            Slots.erase(&Slots[n]);
}

AnimationStore g_anims;

// 帧率无关的指数平滑，用于悬停/按压/开关动画
float EaseAnim(ImGuiID key, float target, float rate)
{
    return g_anims.Ease(key, target, rate, (float)ImGui::GetTime());
}

void EncodeUtf8(ImWchar c, char* out) // out 至少 4 字节
{
    if (c < 0x80) { out[0] = (char)c; out[1] = 0; }
    else if (c < 0x800) { out[0] = (char)(0xC0 | (c >> 6)); out[1] = (char)(0x80 | (c & 0x3F)); out[2] = 0; }
    else { out[0] = (char)(0xE0 | (c >> 12)); out[1] = (char)(0x80 | ((c >> 6) & 0x3F)); out[2] = (char)(0x80 | (c & 0x3F)); out[3] = 0; }
}

// 控件通用：底部加粗描边(WinUI 按钮的标志性细节)
void DrawBottomBorder(ImDrawList* dl, const ImRect& r, float rounding, ImU32 col, float weight)
{
    if ((col >> 24) == 0)
        return;
    const float y = r.Max.y - 1.0f;
    dl->AddLine(ImVec2(r.Min.x + rounding, y), ImVec2(r.Max.x - rounding, y), col, ImMax(1.0f, Sc(weight)));
}

// 键盘/手柄导航焦点框。鼠标点击后 ImGui 同样会把焦点给控件, 因此必须再看
// io.NavVisible(仅键盘/手柄导航时为 true), 否则点一下就会套一圈白框。
void DrawFocusRing(const ImRect& r, float rounding)
{
    if (!ImGui::GetIO().NavVisible || !ImGui::IsItemFocused())
        return;
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const float t = ImMax(1.0f, Sc(2.0f));
    const float gap = ImMax(1.0f, Sc(1.0f));
    dl->AddRect(r.Min - ImVec2(t + gap, t + gap), r.Max + ImVec2(t + gap, t + gap),
                U32(g_palette.FocusBorder), rounding + t + gap, 0, t);
}

// 标签置于控件上方(WinUI Header 模式)
void PreLabel(const char* label)
{
    if (label && label[0] != '\0')
    {
        ImGui::PushStyleColor(ImGuiCol_Text, g_palette.TextPrimary);
        ImGui::TextUnformatted(label);
        ImGui::PopStyleColor();
    }
}

} // namespace Detail

int  AnimationStateCount() { return Detail::g_anims.Slots.size(); }
void ResetAnimationStates() { Detail::g_anims.Slots.resize(0); Detail::g_anims.next_prune = 0.0f; }

// ================================================================ 主题 ====

void ApplyTheme(bool dark)
{
    using namespace Detail;
    ImGuiStyle& style = ImGui::GetStyle();
    Palette& pal = g_palette;
    const ImVec4 white(1, 1, 1, 1), black(0, 0, 0, 1);

    if (dark)
    {
        pal.TextPrimary   = WithAlpha(white, 0.88f);
        pal.TextSecondary = WithAlpha(white, 0.60f);
        pal.TextTertiary  = WithAlpha(white, 0.36f);
        pal.TextOnAccent  = WithAlpha(white, 0.98f);
        pal.Accent        = ImVec4(0x00 / 255.0f, 0x78 / 255.0f, 0xD4 / 255.0f, 1.0f);
        pal.AccentHover   = Mix(pal.Accent, white, 0.14f);
        pal.AccentPressed = Mix(pal.Accent, white, 0.30f);
        pal.AccentText    = ImVec4(0x4C / 255.0f, 0xC2 / 255.0f, 0xFF / 255.0f, 1.0f);
        pal.ControlFill          = WithAlpha(white, 0.067f);
        pal.ControlFillHover     = WithAlpha(white, 0.10f);
        pal.ControlFillPressed   = WithAlpha(white, 0.033f);
        pal.ControlFillDisabled  = WithAlpha(white, 0.033f);
        pal.SelectionFill = WithAlpha(white, 0.067f);
        pal.SubtleHover   = WithAlpha(white, 0.067f);
        pal.SubtlePressed = WithAlpha(white, 0.033f);
        pal.ControlBorder        = WithAlpha(white, 0.10f);
        pal.ControlBorderBottom  = WithAlpha(black, 0.45f);
        pal.CardBackground       = ImVec4(45 / 255.0f, 45 / 255.0f, 45 / 255.0f, 1.0f);
        pal.CardBorder           = WithAlpha(black, 0.31f);
        pal.Surface              = ImVec4(0.176f, 0.176f, 0.176f, 1.0f);
        pal.SliderTrack          = WithAlpha(white, 0.22f);
        pal.Divider              = WithAlpha(white, 0.08f);
        pal.FocusBorder          = WithAlpha(white, 0.88f);
        // WinUI SystemFillColor* 深色档取值(浅色背景上会太亮，两套分开)
        pal.Success = ImVec4(0x6C / 255.0f, 0xCB / 255.0f, 0x5F / 255.0f, 1.0f);
        pal.Warning = ImVec4(0xFC / 255.0f, 0xE1 / 255.0f, 0x00 / 255.0f, 1.0f);
        pal.Error   = ImVec4(0xFF / 255.0f, 0x99 / 255.0f, 0xA4 / 255.0f, 1.0f);
        pal.Info    = WithAlpha(white, 0.70f);
    }
    else
    {
        pal.TextPrimary   = WithAlpha(black, 0.87f);
        pal.TextSecondary = WithAlpha(black, 0.60f);
        pal.TextTertiary  = WithAlpha(black, 0.43f);
        pal.TextOnAccent  = WithAlpha(white, 0.98f);
        pal.Accent        = ImVec4(0x00 / 255.0f, 0x5F / 255.0f, 0xB8 / 255.0f, 1.0f);
        pal.AccentHover   = Mix(pal.Accent, white, 0.16f);
        pal.AccentPressed = Mix(pal.Accent, white, 0.30f);
        pal.AccentText    = pal.Accent;
        pal.ControlFill          = WithAlpha(white, 0.80f);
        pal.ControlFillHover     = Mix(pal.ControlFill, black, 0.10f);
        pal.ControlFillPressed   = Mix(pal.ControlFill, black, 0.16f);
        pal.ControlFillDisabled  = WithAlpha(black, 0.02f);
        // 浅色下面板本身就是近白, 选中底色必须往暗走, 沿用 ControlFill(白@0.80)会完全看不见
        pal.SelectionFill = WithAlpha(black, 0.06f);
        pal.SubtleHover   = WithAlpha(black, 0.037f);
        pal.SubtlePressed = WithAlpha(black, 0.025f);
        pal.ControlBorder        = WithAlpha(black, 0.065f);
        pal.ControlBorderBottom  = WithAlpha(black, 0.12f);
        pal.CardBackground       = WithAlpha(white, 0.82f);
        pal.CardBorder           = WithAlpha(black, 0.06f);
        pal.Surface              = white;
        pal.SliderTrack          = WithAlpha(black, 0.20f);
        pal.Divider              = WithAlpha(black, 0.06f);
        pal.FocusBorder          = WithAlpha(black, 0.82f);
        pal.Success = ImVec4(0x0F / 255.0f, 0x7B / 255.0f, 0x0F / 255.0f, 1.0f);
        pal.Warning = ImVec4(0x9D / 255.0f, 0x5D / 255.0f, 0x00 / 255.0f, 1.0f);
        pal.Error   = ImVec4(0xC4 / 255.0f, 0x2B / 255.0f, 0x1C / 255.0f, 1.0f);
        pal.Info    = WithAlpha(black, 0.60f);
    }

    // ---- ImGuiStyle 度量 ----
    style.WindowRounding     = 8.0f;
    style.ChildRounding      = 8.0f;
    style.PopupRounding      = 8.0f;
    style.FrameRounding      = 4.0f;
    style.ScrollbarRounding  = 6.0f;
    style.GrabRounding       = 4.0f;
    style.TabRounding        = 4.0f;
    style.WindowBorderSize   = 1.0f;
    style.ChildBorderSize    = 1.0f;
    style.PopupBorderSize    = 1.0f;
    style.FrameBorderSize    = 1.0f;
    style.WindowPadding      = ImVec2(16, 16);
    style.ItemSpacing        = ImVec2(8, 8);
    style.ItemInnerSpacing   = ImVec2(8, 6);
    style.CellPadding        = ImVec2(4, 2);
    style.FramePadding       = ImVec2(11, 5);
    style.IndentSpacing      = 16.0f;
    style.ScrollbarSize      = 10.0f;
    style.GrabMinSize        = 12.0f;
    style.WindowTitleAlign   = ImVec2(0.0f, 0.5f);
    style.ButtonTextAlign    = ImVec2(0.5f, 0.5f);

    // ---- 让原生控件也吃到 Fluent 配色 ----
    const ImVec4 window_bg = dark ? ImVec4(0.125f, 0.125f, 0.125f, 1.0f) : ImVec4(0.949f, 0.949f, 0.949f, 1.0f);
    const ImVec4 frame_bg  = dark ? pal.Surface : ImVec4(0.96f, 0.96f, 0.96f, 1.0f);
#define FLUENT_C(idx, v) style.Colors[static_cast<int>(idx)] = (v)
    FLUENT_C(ImGuiCol_Text, pal.TextPrimary);
    FLUENT_C(ImGuiCol_TextDisabled, pal.TextTertiary);
    FLUENT_C(ImGuiCol_WindowBg, window_bg);
    FLUENT_C(ImGuiCol_ChildBg, ImVec4(0, 0, 0, 0));
    FLUENT_C(ImGuiCol_PopupBg, dark ? ImVec4(44 / 255.0f, 44 / 255.0f, 44 / 255.0f, 1.0f) : ImVec4(0.984f, 0.984f, 0.984f, 1.0f));
    FLUENT_C(ImGuiCol_Border, pal.ControlBorder);
    FLUENT_C(ImGuiCol_BorderShadow, ImVec4(0, 0, 0, 0));
    FLUENT_C(ImGuiCol_FrameBg, frame_bg);
    FLUENT_C(ImGuiCol_FrameBgHovered, dark ? ImVec4(0.19f, 0.19f, 0.19f, 1.0f) : ImVec4(0.97f, 0.97f, 0.97f, 1.0f));
    FLUENT_C(ImGuiCol_FrameBgActive, dark ? ImVec4(0.215f, 0.215f, 0.215f, 1.0f) : ImVec4(0.94f, 0.94f, 0.94f, 1.0f));
    FLUENT_C(ImGuiCol_TitleBg, dark ? ImVec4(0.11f, 0.11f, 0.11f, 1.0f) : ImVec4(0.91f, 0.91f, 0.91f, 1.0f));
    FLUENT_C(ImGuiCol_TitleBgActive, dark ? ImVec4(0.145f, 0.145f, 0.145f, 1.0f) : ImVec4(0.98f, 0.98f, 0.98f, 1.0f));
    FLUENT_C(ImGuiCol_TitleBgCollapsed, WithAlpha(window_bg, 0.6f));
    FLUENT_C(ImGuiCol_MenuBarBg, ImVec4(0, 0, 0, 0));
    FLUENT_C(ImGuiCol_ScrollbarBg, ImVec4(0, 0, 0, 0));
    FLUENT_C(ImGuiCol_ScrollbarGrab, WithAlpha(dark ? white : black, 0.28f));
    FLUENT_C(ImGuiCol_ScrollbarGrabHovered, WithAlpha(dark ? white : black, 0.45f));
    FLUENT_C(ImGuiCol_ScrollbarGrabActive, WithAlpha(dark ? white : black, 0.55f));
    FLUENT_C(ImGuiCol_CheckMark, pal.Accent);
    FLUENT_C(ImGuiCol_CheckboxSelectedBg, Mix(pal.ControlFill, pal.Accent, 0.35f));
    FLUENT_C(ImGuiCol_SliderGrab, pal.Accent);
    FLUENT_C(ImGuiCol_SliderGrabActive, pal.AccentHover);
    FLUENT_C(ImGuiCol_Button, pal.ControlFill);
    FLUENT_C(ImGuiCol_ButtonHovered, pal.ControlFillHover);
    FLUENT_C(ImGuiCol_ButtonActive, pal.ControlFillPressed);
    FLUENT_C(ImGuiCol_Header, ImVec4(0, 0, 0, 0));
    FLUENT_C(ImGuiCol_HeaderHovered, pal.SubtleHover);
    FLUENT_C(ImGuiCol_HeaderActive, pal.SubtlePressed);
    FLUENT_C(ImGuiCol_Separator, pal.Divider);
    FLUENT_C(ImGuiCol_SeparatorHovered, pal.Divider);
    FLUENT_C(ImGuiCol_SeparatorActive, pal.Divider);
    FLUENT_C(ImGuiCol_ResizeGrip, WithAlpha(dark ? white : black, 0.15f));
    FLUENT_C(ImGuiCol_ResizeGripHovered, WithAlpha(dark ? white : black, 0.30f));
    FLUENT_C(ImGuiCol_ResizeGripActive, WithAlpha(dark ? white : black, 0.40f));
    FLUENT_C(ImGuiCol_InputTextCursor, pal.TextPrimary);
    // 选中底色不能用 CardBackground: 标签条就画在卡片上, 同色等于看不出选了哪一页。
    // hover 也比选中更深一档, 否则鼠标停在选中标签上会因换色而"掉色"。
    FLUENT_C(ImGuiCol_Tab, ImVec4(0, 0, 0, 0));
    FLUENT_C(ImGuiCol_TabHovered, WithAlpha(dark ? white : black, dark ? 0.10f : 0.09f));
    FLUENT_C(ImGuiCol_TabSelected, pal.SelectionFill);
    FLUENT_C(ImGuiCol_TabSelectedOverline, pal.Accent);
    FLUENT_C(ImGuiCol_TabDimmed, ImVec4(0, 0, 0, 0));
    FLUENT_C(ImGuiCol_TabDimmedSelected, pal.SelectionFill);
    FLUENT_C(ImGuiCol_TabDimmedSelectedOverline, pal.Accent);
    FLUENT_C(ImGuiCol_DockingPreview, WithAlpha(pal.Accent, 0.55f));
    FLUENT_C(ImGuiCol_DockingEmptyBg, dark ? ImVec4(0.08f, 0.08f, 0.08f, 1.0f) : ImVec4(0.88f, 0.88f, 0.88f, 1.0f));
    FLUENT_C(ImGuiCol_PlotLines, pal.AccentText);
    FLUENT_C(ImGuiCol_PlotLinesHovered, pal.Accent);
    FLUENT_C(ImGuiCol_PlotHistogram, pal.AccentText);
    FLUENT_C(ImGuiCol_PlotHistogramHovered, pal.Accent);
    FLUENT_C(ImGuiCol_TableHeaderBg, dark ? ImVec4(0.16f, 0.16f, 0.16f, 1.0f) : ImVec4(0.93f, 0.93f, 0.93f, 1.0f));
    FLUENT_C(ImGuiCol_TableBorderStrong, WithAlpha(dark ? white : black, 0.12f));
    FLUENT_C(ImGuiCol_TableBorderLight, pal.Divider);
    FLUENT_C(ImGuiCol_TableRowBg, ImVec4(0, 0, 0, 0));
    FLUENT_C(ImGuiCol_TableRowBgAlt, WithAlpha(dark ? white : black, 0.02f));
    FLUENT_C(ImGuiCol_TextLink, pal.AccentText);
    FLUENT_C(ImGuiCol_TextSelectedBg, WithAlpha(pal.Accent, dark ? 0.45f : 0.30f));
    FLUENT_C(ImGuiCol_TreeLines, pal.ControlBorder);
    FLUENT_C(ImGuiCol_DragDropTarget, pal.AccentText);
    FLUENT_C(ImGuiCol_DragDropTargetBg, WithAlpha(pal.Accent, 0.15f));
    FLUENT_C(ImGuiCol_UnsavedMarker, pal.TextSecondary);
    FLUENT_C(ImGuiCol_NavCursor, pal.FocusBorder);
    FLUENT_C(ImGuiCol_NavWindowingHighlight, WithAlpha(white, 0.70f));
    FLUENT_C(ImGuiCol_NavWindowingDimBg, WithAlpha(black, 0.50f));
    FLUENT_C(ImGuiCol_ModalWindowDimBg, WithAlpha(black, 0.50f));
#undef FLUENT_C
}

// ================================================================ 字体 ====

bool LoadFonts(float base_size, bool with_cjk)
{
    using namespace Detail;
    // AddFontFromFileTTF 对缺失文件会直接 assert，因此先探测存在性
    auto try_add = [](ImFontAtlas* atlas, const char* path, const ImFontConfig* cfg, const ImWchar* ranges) -> ImFont* {
        ImFileHandle f = ImFileOpen(path, "rb");
        if (!f)
            return nullptr;
        ImFileClose(f);
        return atlas->AddFontFromFileTTF(path, 0.0f, cfg, ranges);
    };

    ImGuiIO& io = ImGui::GetIO();
    ImGuiStyle& style = ImGui::GetStyle();
    style.FontSizeBase = base_size;
    g_font_base = base_size;
    ImFontAtlas* atlas = io.Fonts;

    static const char* kTextCandidates[] = {
        "C:/Windows/Fonts/segoevls.ttf",   // Segoe UI Variable(部分 Win11 发行名)
        "C:/Windows/Fonts/segoeui.ttf",    // Segoe UI(Win10/11)
        "C:/Windows/Fonts/arial.ttf",
    };
    ImFont* main_font = nullptr;
    for (const char* path : kTextCandidates)
        if ((main_font = try_add(atlas, path, nullptr, nullptr)) != nullptr)
            break;
    g_font_regular = main_font;

    const ImWchar* cjk_ranges = with_cjk ? atlas->GetGlyphRangesChineseFull() : nullptr;
    const char* kCjkPath = "C:/Windows/Fonts/msyh.ttc";
    if (with_cjk && main_font)
    {
        ImFontConfig cfg;
        cfg.MergeMode = true; // 合并进上一个加载的字体，仅补齐中文字形
        try_add(atlas, kCjkPath, &cfg, cjk_ranges);
    }

    g_font_semibold = try_add(atlas, "C:/Windows/Fonts/segoeuib.ttf", nullptr, nullptr);
    if (g_font_semibold && with_cjk)
    {
        ImFontConfig cfg;
        cfg.MergeMode = true;
        try_add(atlas, kCjkPath, &cfg, cjk_ranges);
    }

    static const char* kIconCandidates[] = {
        "C:/Windows/Fonts/SegoeIcons.ttf", // Segoe Fluent Icons(Win11)
        "C:/Windows/Fonts/segmdl2.ttf",    // Segoe MDL2 Assets(Win10)
    };
    static const ImWchar icon_ranges[] = { 0xE600, 0xEFFF, 0 };
    for (const char* path : kIconCandidates)
        if ((g_icon_font = try_add(atlas, path, nullptr, icon_ranges)) != nullptr)
            break;

    return main_font != nullptr;
}

ImFont* GetIconFont() { return Detail::g_icon_font; }

} // namespace Fluent
