// im_fluent_core.cpp - 全局状态、共享辅助实现、主题安装、字体加载
#include "im_fluent_internal.h"
#include <stdlib.h>
#include <string.h>

namespace Fluent {

Palette g_palette;
Metrics g_metrics;

static bool s_theme_dark = true;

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
// 查表走开放寻址哈希(键 -> Slots 下标), 避免每次 EaseAnim 都线性扫最多 512 项。
static ImU32 AnimBucketIndex(ImGuiID key)
{
    // 32 位整数混合(finalizer), 避免 ImGuiID 高位相近的键在取模后聚成一簇
    ImU32 h = (ImU32)key;
    h ^= h >> 16;
    h *= 0x7feb352dU;
    h ^= h >> 15;
    h *= 0x846ca68bU;
    h ^= h >> 16;
    return h & (ImU32)(AnimationStore::kBucketCount - 1);
}

void AnimationStore::Reset()
{
    Slots.resize(0);
    Buckets.resize(0);
    next_prune = 0.0f;
}

void AnimationStore::RebuildBuckets()
{
    Buckets.resize(kBucketCount);
    for (int i = 0; i < kBucketCount; ++i)
        Buckets[i] = -1;
    for (int i = 0; i < Slots.Size; ++i)
    {
        int b = (int)AnimBucketIndex(Slots[i].Key);
        while (Buckets[b] != -1)
            b = (b + 1) & (kBucketCount - 1);
        Buckets[b] = i;
    }
}

int AnimationStore::FindSlot(ImGuiID key) const
{
    if (Buckets.Size != kBucketCount)
        return -1;
    int b = (int)AnimBucketIndex(key);
    while (Buckets[b] != -1)
    {
        const int idx = Buckets[b];
        if (Slots[idx].Key == key)
            return idx;
        b = (b + 1) & (kBucketCount - 1);
    }
    return -1;
}

float AnimationStore::Ease(ImGuiID key, float target, float rate, float now)
{
    // 换了 ImGui 上下文, 旧键全部作废(GetID 派生自上下文内的窗口与 ID 栈)。
    // 只比指针不够: 销毁后重建很可能拿回同一块内存, 指针看不出来。同一上下文里时间只会
    // 往前走, 所以"时间倒退"是第二个信号。两条都不成立的极端情况(新上下文的时间线正好
    // 接在旧的后面)最多多留一条旧通道, 最多影响一次淡入的起点, kIdleExpire 内会被回收。
    if (ctx != ImGui::GetCurrentContext() || now < last_now)
    {
        ctx = ImGui::GetCurrentContext();
        Reset();
    }
    last_now = now;

    const int idx = FindSlot(key);
    if (idx < 0)
    {
        if (Slots.Size >= kMaxSlots)
        {
            Prune(now);
            if (Slots.Size >= kMaxSlots)
            {
                // 剪完仍满: 淘汰最久没被刷新的一条, 保证表不会继续长大
                int oldest = 0;
                for (int n = 1; n < Slots.Size; ++n)
                    if (Slots[n].Last < Slots[oldest].Last)
                        oldest = n;
                Slots.erase(&Slots[oldest]);
                RebuildBuckets();
            }
        }
        AnimSlot e; e.Key = key; e.Value = target; e.Last = now;
        Slots.push_back(e);
        if (Buckets.Size != kBucketCount)
        {
            RebuildBuckets();
        }
        else
        {
            int b = (int)AnimBucketIndex(key);
            while (Buckets[b] != -1)
                b = (b + 1) & (kBucketCount - 1);
            Buckets[b] = Slots.Size - 1;
        }
        return target; // 新通道没有历史, 直接落在目标上(与旧实现一致, 避免开机时全场淡入)
    }

    AnimSlot& slot = Slots[idx];
    const float dt = ImMax(now - slot.Last, 0.0f);
    slot.Last = now;
    slot.Value += (target - slot.Value) * (1.0f - expf(-dt * rate));
    if (fabsf(target - slot.Value) < 0.004f)
        slot.Value = target;

    if (now >= next_prune)
        Prune(now);
    return slot.Value;
}

void AnimationStore::Prune(float now)
{
    next_prune = now + kPruneInterval;
    int w = 0;
    for (int i = 0; i < Slots.Size; ++i)
    {
        if (now - Slots[i].Last <= kIdleExpire)
        {
            if (w != i)
                Slots[w] = Slots[i];
            w++;
        }
    }
    if (w != Slots.Size)
    {
        Slots.resize(w);
        RebuildBuckets();
    }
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

void Utf8Truncate(char* s)
{
    if (s == nullptr)
        return;
    char* w = s;
    const char* p = s;
    while (*p != '\0')
    {
        const unsigned char c = (unsigned char)*p;
        int len = 1;
        if (c >= 0x80)
        {
            if ((c & 0xE0) == 0xC0) len = 2;
            else if ((c & 0xF0) == 0xE0) len = 3;
            else if ((c & 0xF8) == 0xF0) len = 4;
            else len = 0; // 非法首字节(续字节/超长编码), 丢弃
        }
        bool ok = len > 0;
        for (int i = 1; ok && i < len; ++i)
        {
            const unsigned char cc = (unsigned char)p[i];
            if (cc == '\0' || (cc & 0xC0) != 0x80)
                ok = false;
        }
        if (!ok)
        {
            p++;
            continue;
        }
        if (w != p)
            memmove(w, p, len);
        w += len;
        p += len;
    }
    *w = '\0';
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
void DrawFocusRingAt(const ImRect& r, float rounding)
{
    // 鼠标点击时 ImGui 会把 NavVisible 置 false; 只有键盘/手柄导航才画焦点环。
    // 否则点击选中 ListView 行后, 选中框外面会再套一圈粗 FocusBorder。
    if (!ImGui::GetIO().NavVisible)
        return;
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const float t = ImMax(1.0f, Sc(2.0f));
    const float gap = ImMax(1.0f, Sc(1.0f));
    dl->AddRect(r.Min - ImVec2(t + gap, t + gap), r.Max + ImVec2(t + gap, t + gap),
                U32(g_palette.FocusBorder), rounding + t + gap, 0, t);
}

void DrawFocusRing(const ImRect& r, float rounding)
{
    if (!ImGui::IsItemFocused())
        return;
    DrawFocusRingAt(r, rounding);
}

// 图标字体缺失时的矢量退化。码点来自 fluent_icons.h 的常用字形(以及各控件内部使用的
// 箭头); 其余码点画一个中性的小方框占位, 保证界面上不出现表示"缺字"的 '?'。
static void DrawIconVector(const ImRect& r, ImWchar glyph, ImU32 col, float font_size)
{
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const float side = ImMin(ImMin(r.GetWidth(), r.GetHeight()), font_size * 0.9f);
    if (side < 4.0f)
        return;

    const ImVec2 c = r.GetCenter();
    const float h = side * 0.5f;
    const float t = ImMax(1.2f, side * 0.085f);
    const float kPi = 3.14159265358979323846f;
    auto P = [c, h](float x, float y) { return ImVec2(c.x + x * h, c.y + y * h); };
    auto Seg = [dl, col, t](const ImVec2& a, const ImVec2& b) { dl->AddLine(a, b, col, t); };
    auto Tri = [dl, col, t](const ImVec2& a, const ImVec2& b, const ImVec2& d)
    {
        const ImVec2 pts[3] = { a, b, d };
        dl->AddPolyline(pts, 3, col, ImDrawFlags_Closed, t);
    };

    switch (glyph)
    {
    case Icon::GlobalNavButton:
        Seg(P(-0.65f, -0.42f), P(0.65f, -0.42f));
        Seg(P(-0.65f, 0.0f),  P(0.65f, 0.0f));
        Seg(P(-0.65f, 0.42f), P(0.65f, 0.42f));
        break;
    case Icon::Add:
        Seg(P(-0.62f, 0.0f), P(0.62f, 0.0f));
        Seg(P(0.0f, -0.62f), P(0.0f, 0.62f));
        break;
    case Icon::Cancel:
    case Icon::ChromeClose:
        Seg(P(-0.52f, -0.52f), P(0.52f, 0.52f));
        Seg(P(0.52f, -0.52f), P(-0.52f, 0.52f));
        break;
    case Icon::More:
        dl->AddCircleFilled(P(-0.52f, 0.0f), h * 0.15f, col);
        dl->AddCircleFilled(P(0.0f, 0.0f), h * 0.15f, col);
        dl->AddCircleFilled(P(0.52f, 0.0f), h * 0.15f, col);
        break;
    case Icon::ChevronDown:
        Seg(P(-0.5f, -0.25f), P(0.0f, 0.25f));
        Seg(P(0.0f, 0.25f), P(0.5f, -0.25f));
        break;
    case Icon::ChevronUp:
        Seg(P(-0.5f, 0.25f), P(0.0f, -0.25f));
        Seg(P(0.0f, -0.25f), P(0.5f, 0.25f));
        break;
    case Icon::ChevronLeft:
        Seg(P(0.25f, -0.5f), P(-0.25f, 0.0f));
        Seg(P(-0.25f, 0.0f), P(0.25f, 0.5f));
        break;
    case Icon::ChevronRight:
        Seg(P(-0.25f, -0.5f), P(0.25f, 0.0f));
        Seg(P(0.25f, 0.0f), P(-0.25f, 0.5f));
        break;
    case Icon::CheckMark:
        Seg(P(-0.62f, 0.02f), P(-0.18f, 0.46f));
        Seg(P(-0.18f, 0.46f), P(0.66f, -0.44f));
        break;
    case Icon::Search:
        dl->AddCircle(P(-0.18f, -0.18f), h * 0.5f, col, 20, t);
        Seg(P(0.18f, 0.18f), P(0.68f, 0.68f));
        break;
    case Icon::Settings:
        dl->AddCircle(c, h * 0.42f, col, 24, t);
        dl->AddCircleFilled(c, h * 0.16f, col);
        for (int i = 0; i < 8; i++)
        {
            const float a = i * kPi * 0.25f;
            Seg(ImVec2(c.x + cosf(a) * h * 0.54f, c.y + sinf(a) * h * 0.54f),
                ImVec2(c.x + cosf(a) * h * 0.78f, c.y + sinf(a) * h * 0.78f));
        }
        break;
    case Icon::Refresh:
    {
        dl->PathClear();
        dl->PathArcTo(c, h * 0.68f, -2.2f, 1.7f, 24);
        dl->PathStroke(col, 0, t);
        const float a = 1.7f;
        const ImVec2 tip(c.x + cosf(a) * h * 0.68f, c.y + sinf(a) * h * 0.68f);
        Tri(ImVec2(tip.x + cosf(a + kPi * 0.5f) * h * 0.42f, tip.y + sinf(a + kPi * 0.5f) * h * 0.42f),
            ImVec2(tip.x + cosf(a + kPi * 0.78f) * h * 0.34f, tip.y + sinf(a + kPi * 0.78f) * h * 0.34f),
            ImVec2(tip.x + cosf(a - kPi * 0.22f) * h * 0.34f, tip.y + sinf(a - kPi * 0.22f) * h * 0.34f));
        break;
    }
    case Icon::Delete:
        Seg(P(-0.66f, -0.52f), P(0.66f, -0.52f));
        Seg(P(-0.22f, -0.52f), P(-0.22f, -0.72f));
        Seg(P(-0.22f, -0.72f), P(0.22f, -0.72f));
        Seg(P(0.22f, -0.72f), P(0.22f, -0.52f));
        Seg(P(-0.5f, -0.38f), P(-0.4f, 0.68f));
        Seg(P(-0.4f, 0.68f), P(0.4f, 0.68f));
        Seg(P(0.4f, 0.68f), P(0.5f, -0.38f));
        Seg(P(-0.16f, -0.14f), P(-0.12f, 0.4f));
        Seg(P(0.16f, -0.14f), P(0.12f, 0.4f));
        break;
    case Icon::Save:
        dl->AddRect(P(-0.68f, -0.68f), P(0.68f, 0.68f), col, h * 0.16f, 0, t);
        dl->AddRect(P(-0.32f, -0.68f), P(0.32f, -0.16f), col, 0.0f, 0, t);
        dl->AddRectFilled(P(-0.34f, 0.18f), P(0.34f, 0.68f), col, h * 0.08f);
        break;
    case Icon::Play:
        dl->AddTriangleFilled(P(-0.42f, -0.6f), P(0.64f, 0.0f), P(-0.42f, 0.6f), col);
        break;
    case Icon::Pause:
        dl->AddRectFilled(P(-0.5f, -0.6f), P(-0.14f, 0.6f), col);
        dl->AddRectFilled(P(0.14f, -0.6f), P(0.5f, 0.6f), col);
        break;
    case Icon::Home:
        Seg(P(-0.72f, -0.05f), P(0.0f, -0.72f));
        Seg(P(0.0f, -0.72f), P(0.72f, -0.05f));
        Seg(P(-0.5f, 0.08f), P(-0.5f, 0.68f));
        Seg(P(-0.5f, 0.68f), P(0.5f, 0.68f));
        Seg(P(0.5f, 0.68f), P(0.5f, 0.08f));
        Seg(P(-0.16f, 0.68f), P(-0.16f, 0.24f));
        Seg(P(-0.16f, 0.24f), P(0.16f, 0.24f));
        Seg(P(0.16f, 0.24f), P(0.16f, 0.68f));
        break;
    case Icon::Contact:
        dl->AddCircle(P(0.0f, -0.3f), h * 0.28f, col, 18, t);
        dl->PathClear();
        dl->PathArcTo(P(0.0f, 0.82f), h * 0.56f, -kPi * 1.15f, -kPi * 0.85f, 16);
        dl->PathStroke(col, 0, t);
        break;
    case Icon::Calendar:
        dl->AddRect(P(-0.68f, -0.52f), P(0.68f, 0.68f), col, h * 0.14f, 0, t);
        Seg(P(-0.68f, -0.16f), P(0.68f, -0.16f));
        Seg(P(-0.3f, -0.82f), P(-0.3f, -0.42f));
        Seg(P(0.3f, -0.82f), P(0.3f, -0.42f));
        break;
    case Icon::Mail:
        dl->AddRect(P(-0.7f, -0.46f), P(0.7f, 0.5f), col, h * 0.08f, 0, t);
        Seg(P(-0.7f, -0.46f), P(0.0f, 0.1f));
        Seg(P(0.0f, 0.1f), P(0.7f, -0.46f));
        break;
    case Icon::Info:
        dl->AddCircle(c, h * 0.72f, col, 24, t);
        dl->AddCircleFilled(P(0.0f, -0.32f), h * 0.1f, col);
        Seg(P(0.0f, -0.08f), P(0.0f, 0.42f));
        break;
    case Icon::Warning:
        Tri(P(0.0f, -0.7f), P(0.72f, 0.62f), P(-0.72f, 0.62f));
        Seg(P(0.0f, -0.28f), P(0.0f, 0.14f));
        dl->AddCircleFilled(P(0.0f, 0.4f), h * 0.09f, col);
        break;
    case Icon::ErrorBadge:
        dl->AddCircle(c, h * 0.72f, col, 24, t);
        Seg(P(-0.3f, -0.3f), P(0.3f, 0.3f));
        Seg(P(0.3f, -0.3f), P(-0.3f, 0.3f));
        break;
    case Icon::ChromeMinimize:
        Seg(P(-0.6f, 0.0f), P(0.6f, 0.0f));
        break;
    case Icon::ChromeMaximize:
        dl->AddRect(P(-0.58f, -0.58f), P(0.58f, 0.58f), col, 0.0f, 0, t);
        break;
    case Icon::ChromeRestore:
        dl->AddRect(P(-0.36f, -0.36f), P(0.68f, 0.68f), col, 0.0f, 0, t);
        dl->AddRect(P(-0.68f, -0.68f), P(0.36f, 0.36f), col, 0.0f, 0, t);
        break;
    default:
        // 未知码点: 中性占位(圆角小方框 + 中心点), 至少不显示缺字方框
        dl->AddRect(P(-0.52f, -0.52f), P(0.52f, 0.52f), col, h * 0.22f, 0, t);
        dl->AddCircleFilled(c, h * 0.13f, col);
        break;
    }
}

void DrawIconGlyph(const ImRect& r, ImWchar glyph, ImU32 col, float font_size)
{
    if (glyph == 0 || font_size <= 0.0f)
        return;
    if (IconFontHasGlyph(glyph, font_size))
    {
        char utf8[5] = {};
        EncodeUtf8(glyph, utf8);
        ImGui::PushFont(g_icon_font, font_size);
        const ImVec2 sz = ImGui::CalcTextSize(utf8, nullptr, true);
        ImGui::PushStyleColor(ImGuiCol_Text, ImGui::ColorConvertU32ToFloat4(col));
        ImGui::RenderText(ImVec2(r.GetCenter().x - sz.x * 0.5f, r.GetCenter().y - sz.y * 0.5f), utf8, nullptr, true);
        ImGui::PopStyleColor();
        ImGui::PopFont();
        return;
    }
    // font_size 是 PushFont 用的未缩放基准字号; 矢量退化直接画在像素坐标里,
    // 需要补上 ImGui 当前的全局字体缩放(FontScaleDpi / FontScaleMain 等)。
    const float ui_scale = (ImGui::GetStyle().FontSizeBase > 0.0f)
        ? (ImGui::GetFontSize() / ImGui::GetStyle().FontSizeBase) : 1.0f;
    DrawIconVector(r, glyph, col, font_size * ui_scale);
}

void DrawExpandChevron(const ImRect& r, float anim, ImU32 col, float font_size)
{
    const float a = ImClamp(anim, 0.0f, 1.0f);
    const ImVec4 c = ImGui::ColorConvertU32ToFloat4(col);
    if (a < 0.995f)
        DrawIconGlyph(r, Icon::ChevronRight, U32(WithAlpha(c, c.w * (1.0f - a))), font_size);
    if (a > 0.005f)
        DrawIconGlyph(r, Icon::ChevronDown, U32(WithAlpha(c, c.w * a)), font_size);
}

// 标签置于控件上方(WinUI Header 模式)
void PreLabel(const char* label)
{
    if (label && label[0] != '\0')
    {
        // 按 ImGui 惯例, "##" 之后是只参与 ID 的隐藏部分, 不能画到界面上
        const char* end = ImGui::FindRenderedTextEnd(label);
        if (end > label)
        {
            ImGui::PushStyleColor(ImGuiCol_Text, g_palette.TextPrimary);
            ImGui::TextUnformatted(label, end);
            ImGui::PopStyleColor();
        }
    }
}

} // namespace Detail

int  AnimationStateCount() { return Detail::g_anims.Slots.size(); }
void ResetAnimationStates() { Detail::g_anims.Reset(); }

// ================================================================ 主题 ====

void ApplyTheme(bool dark)
{
    using namespace Detail;
    // 上下文销毁后重建时地址可能复用(光比指针靠不住), 用"是否属于当前字体图集"判定旧字体指针是否还有效
    {
        ImFontAtlas* atlas = ImGui::GetIO().Fonts;
        auto alive = [atlas](ImFont* f) -> bool {
            if (f == nullptr || atlas == nullptr)
                return false;
            for (int i = 0; i < atlas->Fonts.Size; ++i)
                if (atlas->Fonts[i] == f)
                    return true;
            return false;
        };
        if (!alive(g_font_regular))   g_font_regular = nullptr;
        if (!alive(g_font_semibold))  g_font_semibold = nullptr;
        if (!alive(g_icon_font))      g_icon_font = nullptr;
    }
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
    s_theme_dark = dark;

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

    SyncStyleFromPalette();
}

void SyncStyleFromPalette()
{
    using namespace Detail;
    ImGuiStyle& style = ImGui::GetStyle();
    Palette& pal = g_palette;
    const ImVec4 white(1, 1, 1, 1), black(0, 0, 0, 1);
    const bool dark = s_theme_dark;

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

namespace {

bool FontFileReadable(const char* path)
{
    if (path == nullptr || path[0] == '\0')
        return false;
    ImFileHandle f = ImFileOpen(path, "rb");
    if (!f)
        return false;
    ImFileClose(f);
    return true;
}

const char* FirstReadable(const char* const* candidates, int count)
{
    for (int i = 0; i < count; ++i)
        if (FontFileReadable(candidates[i]))
            return candidates[i];
    return nullptr;
}

const char* EnvOrCandidates(const char* env_name, const char* const* candidates, int count)
{
    const char* env = getenv(env_name);
    return FontFileReadable(env) ? env : FirstReadable(candidates, count);
}

const char* AutoTextFont()
{
#if defined(_WIN32)
    static const char* const kCandidates[] = {
        "C:/Windows/Fonts/segoevls.ttf",   // Segoe UI Variable(部分 Win11 发行名)
        "C:/Windows/Fonts/segoeui.ttf",    // Segoe UI(Win10/11)
        "C:/Windows/Fonts/arial.ttf",
    };
#elif defined(__APPLE__)
    static const char* const kCandidates[] = {
        "/System/Library/Fonts/SFNS.ttf",
        "/System/Library/Fonts/Helvetica.ttc",
        "/Library/Fonts/Arial.ttf",
    };
#else
    static const char* const kCandidates[] = {
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
        "/usr/share/fonts/truetype/noto/NotoSans-Regular.ttf",
        "/usr/share/fonts/opentype/noto/NotoSans-Regular.otf",
        "/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf",
        "/usr/share/fonts/truetype/wqy/wqy-microhei.ttc",
    };
#endif
    return EnvOrCandidates("FLUENT_FONT", kCandidates, IM_COUNTOF(kCandidates));
}

const char* AutoBoldFont()
{
#if defined(_WIN32)
    static const char* const kCandidates[] = { "C:/Windows/Fonts/segoeuib.ttf" };
#elif defined(__APPLE__)
    static const char* const kCandidates[] = {
        "/System/Library/Fonts/Helvetica.ttc",
    };
#else
    static const char* const kCandidates[] = {
        "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf",
        "/usr/share/fonts/truetype/noto/NotoSans-Bold.ttf",
        "/usr/share/fonts/truetype/liberation/LiberationSans-Bold.ttf",
    };
#endif
    return EnvOrCandidates("FLUENT_FONT_BOLD", kCandidates, IM_COUNTOF(kCandidates));
}

const char* AutoCjkFont()
{
#if defined(_WIN32)
    static const char* const kCandidates[] = { "C:/Windows/Fonts/msyh.ttc" };
#elif defined(__APPLE__)
    static const char* const kCandidates[] = {
        "/System/Library/Fonts/PingFang.ttc",
        "/System/Library/Fonts/STHeiti Light.ttc",
    };
#else
    static const char* const kCandidates[] = {
        "/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc",
        "/usr/share/fonts/opentype/noto/NotoSansCJKsc-Regular.otf",
        "/usr/share/fonts/noto-cjk/NotoSansCJK-Regular.ttc",
        "/usr/share/fonts/truetype/noto/NotoSansCJK-Regular.ttc",
        "/usr/share/fonts/truetype/wqy/wqy-microhei.ttc",
        "/usr/share/fonts/truetype/wqy/wqy-zenhei.ttc",
        "/usr/share/fonts/truetype/arphic/uming.ttc",
        "/usr/share/fonts/truetype/droid/DroidSansFallbackFull.ttf",
    };
#endif
    return EnvOrCandidates("FLUENT_FONT_CJK", kCandidates, IM_COUNTOF(kCandidates));
}

const char* AutoIconFont()
{
#if defined(_WIN32)
    static const char* const kCandidates[] = {
        "C:/Windows/Fonts/SegoeIcons.ttf", // Segoe Fluent Icons(Win11)
        "C:/Windows/Fonts/segmdl2.ttf",    // Segoe MDL2 Assets(Win10)
    };
    return EnvOrCandidates("FLUENT_FONT_ICONS", kCandidates, IM_COUNTOF(kCandidates));
#elif defined(__APPLE__)
    const char* env = getenv("FLUENT_FONT_ICONS");
    if (FontFileReadable(env))
        return env;
    static const char* const kCandidates[] = {
        "/Library/Fonts/Segoe Fluent Icons.ttf",
        "/Library/Fonts/SegoeIcons.ttf",
        "/Library/Fonts/segmdl2.ttf",
    };
    return FirstReadable(kCandidates, IM_COUNTOF(kCandidates));
#else
    // Linux 不预装 Segoe 图标字体, 但常见于 Wine 前缀 / 发行版的 Windows 字体包
    // (如 /usr/share/fonts/WindowsFonts), 以及用户手工放进 ~/.local/share/fonts 的副本。
    const char* env = getenv("FLUENT_FONT_ICONS");
    if (FontFileReadable(env))
        return env;
    static const char* const kCandidates[] = {
        "/usr/share/fonts/WindowsFonts/SegoeIcons.ttf",
        "/usr/share/fonts/WindowsFonts/segmdl2.ttf",
        "/usr/share/fonts/winfonts/SegoeIcons.ttf",
        "/usr/share/fonts/winfonts/segmdl2.ttf",
        "/usr/share/fonts/SegoeIcons.ttf",
        "/usr/share/fonts/segmdl2.ttf",
        "/usr/local/share/fonts/WindowsFonts/SegoeIcons.ttf",
        "/usr/local/share/fonts/WindowsFonts/segmdl2.ttf",
        "/usr/local/share/fonts/SegoeIcons.ttf",
        "/usr/local/share/fonts/segmdl2.ttf",
    };
    if (const char* p = FirstReadable(kCandidates, IM_COUNTOF(kCandidates)))
        return p;

    const char* home = getenv("HOME");
    if (home != nullptr && home[0] != '\0')
    {
        static const char* const kHomeRels[] = {
            "/.local/share/fonts/SegoeIcons.ttf",
            "/.local/share/fonts/segmdl2.ttf",
            "/.fonts/SegoeIcons.ttf",
            "/.fonts/segmdl2.ttf",
            "/.wine/drive_c/windows/Fonts/SegoeIcons.ttf",
            "/.wine/drive_c/windows/Fonts/segmdl2.ttf",
        };
        static char path_buf[1024];
        for (int i = 0; i < IM_COUNTOF(kHomeRels); i++)
        {
            snprintf(path_buf, sizeof(path_buf), "%s%s", home, kHomeRels[i]);
            if (FontFileReadable(path_buf))
                return path_buf;
        }
    }
    return nullptr;
#endif
}

// Noto CJK 的 .ttc 是合集文件: face 0=JP / 1=KR / 2=SC / 3=TC。ImGui 默认取 FontNo=0,
// 会拿到日文字形; 某些汉字(如"复")在 JP face 里的字形明显偏窄, 和简体中文混排很难看。
// 识别到 Noto CJK 合集时显式选简体中文 face。
int PreferredCjkFontNo(const char* path)
{
    if (path == nullptr)
        return 0;
    const size_t n = strlen(path);
    const bool is_ttc = n >= 4 && (strcmp(path + n - 4, ".ttc") == 0 || strcmp(path + n - 4, ".TTC") == 0);
    if (!is_ttc)
        return 0;
    if (strstr(path, "NotoSansCJK") != nullptr || strstr(path, "NotoSerifCJK") != nullptr)
        return 2; // Noto CJK TTC: JP, KR, SC, TC, HK
    return 0;
}

} // namespace

bool LoadFonts(const FontConfig& cfg)
{
    using namespace Detail;
    const float base_size = cfg.base_size > 0.0f ? cfg.base_size : 16.0f;
    // AddFontFromFileTTF 对缺失文件会直接 assert，因此先探测存在性
    auto try_add = [base_size](ImFontAtlas* atlas, const char* path, const ImFontConfig* font_cfg,
                               const ImWchar* ranges) -> ImFont* {
        if (!FontFileReadable(path))
            return nullptr;
        // 必须显式给字号: 传 0 时 ImFontConfig 的 SizePixels 默认是 0(不是 FontSizeBase),
        // 旧版无纹理更新能力的后端在 Build() 时会断言 font_size > 0。
        return atlas->AddFontFromFileTTF(path, base_size, font_cfg, ranges);
    };

    ImGuiIO& io = ImGui::GetIO();
    ImGuiStyle& style = ImGui::GetStyle();
    style.FontSizeBase = base_size;
    g_font_base = base_size;
    ImFontAtlas* atlas = io.Fonts;

    const char* text_path = FontFileReadable(cfg.text) ? cfg.text : AutoTextFont();
    const char* bold_path = FontFileReadable(cfg.text_bold) ? cfg.text_bold : AutoBoldFont();
    const char* cjk_path = cfg.with_cjk ? (FontFileReadable(cfg.cjk) ? cfg.cjk : AutoCjkFont()) : nullptr;
    const char* icon_path = FontFileReadable(cfg.icons) ? cfg.icons : AutoIconFont();
    const ImWchar* cjk_ranges = cfg.with_cjk ? atlas->GetGlyphRangesChineseFull() : nullptr;

    ImFont* main_font = try_add(atlas, text_path, nullptr, nullptr);
    bool main_is_cjk = false;
    if (main_font == nullptr && cjk_path != nullptr)
    {
        // 没有拉丁字体可用时, 直接把中文字体当主字体(仍比退化回内置点阵字体好看)
        ImFontConfig cjk_main_cfg;
        cjk_main_cfg.FontNo = PreferredCjkFontNo(cjk_path);
        main_font = try_add(atlas, cjk_path, &cjk_main_cfg, cjk_ranges);
        main_is_cjk = main_font != nullptr;
    }
    // 先记下主字体, 再以 MergeMode 往它(上一个加入的字体)里补中文字形
    if (main_font != nullptr && cfg.with_cjk && cjk_path != nullptr && !main_is_cjk)
    {
        ImFontConfig merge_cfg;
        merge_cfg.MergeMode = true; // 合并进上一个加载的字体，仅补齐中文字形
        merge_cfg.FontNo = PreferredCjkFontNo(cjk_path); // .ttc 合集里选简体中文 face
        try_add(atlas, cjk_path, &merge_cfg, cjk_ranges);
    }
    g_font_regular = main_font;

    ImFont* bold_font = try_add(atlas, bold_path, nullptr, nullptr);
    if (bold_font != nullptr && cfg.with_cjk && cjk_path != nullptr && bold_path != nullptr)
    {
        ImFontConfig merge_cfg;
        merge_cfg.MergeMode = true;
        merge_cfg.FontNo = PreferredCjkFontNo(cjk_path);
        try_add(atlas, cjk_path, &merge_cfg, cjk_ranges);
    }
    g_font_semibold = bold_font;

    static const ImWchar icon_ranges[] = { 0xE600, 0xEFFF, 0 };
    g_icon_font = try_add(atlas, icon_path, nullptr, icon_ranges);

    if (main_font != nullptr)
        io.FontDefault = main_font;
    return main_font != nullptr;
}

bool LoadFonts(float base_size, bool with_cjk)
{
    FontConfig cfg;
    cfg.with_cjk = with_cjk;
    cfg.base_size = base_size;
    return LoadFonts(cfg);
}

ImFont* GetIconFont() { return Detail::g_icon_font; }

} // namespace Fluent
