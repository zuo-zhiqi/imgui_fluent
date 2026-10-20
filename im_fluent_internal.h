// im_fluent_internal.h - 库内部共享辅助(仅供 fluent 实现文件使用, 不面向使用者)
#ifndef IM_FLUENT_INTERNAL_H
#define IM_FLUENT_INTERNAL_H

#ifndef IMGUI_DEFINE_MATH_OPERATORS
#define IMGUI_DEFINE_MATH_OPERATORS
#endif

#include "imconfig.h"
#include "imgui.h"
#include "imgui_internal.h"
#include "im_fluent.h"

#include <math.h>
#include <stdio.h>
#include <stdarg.h>
#include <float.h>

namespace Fluent {
namespace Detail {

// ---- 字体状态(im_fluent_core.cpp 定义) ----
extern float   g_font_base;      // LoadFonts 记录的 FontSizeBase, 度量换算基准
extern ImFont* g_font_regular;
extern ImFont* g_font_semibold;
extern ImFont* g_icon_font;

// ---- 通用辅助 ----
inline float Sc(float v) { return v * (ImGui::GetFontSize() / g_font_base); }
inline ImU32 U32(const ImVec4& c) { return ImGui::GetColorU32(c); }

ImVec4 WithAlpha(const ImVec4& c, float a);
ImVec4 Mix(const ImVec4& a, const ImVec4& b, float t);
float  Luminance(const ImVec4& c);
ImGuiID Mix2(ImGuiID a, ImGuiID b);

// 动画通道状态表: 键 -> (当前值, 最后刷新时刻)。见 im_fluent_core.cpp 里的注释。
// 表大小有硬上限, 空闲超过 kIdleExpire 的通道会被回收, 所以内存有界。
struct AnimationStore {
    struct AnimSlot { ImGuiID Key; float Value; float Last; };

    static constexpr int   kMaxSlots     = 512;   // 一屏所有控件的 hover/press/选中通道之和也用不满
    static constexpr float kIdleExpire   = 2.0f;  // 空闲即"这一帧没被画到", 此时值早已收敛, 丢弃无损
    static constexpr float kPruneInterval = 0.5f; // 回收最多每 0.5 秒扫一遍, 不在每帧做

    ImVector<AnimSlot> Slots;
    ImGuiContext*      ctx        = nullptr;
    float              next_prune = 0.0f;
    float              last_now   = -1.0f;  // 上次看到的 ImGui 时间, 用于识别时间倒退(= 换了上下文)

    float Ease(ImGuiID key, float target, float rate, float now);
    void  Prune(float now);
};

extern AnimationStore g_anims;

float  EaseAnim(ImGuiID key, float target, float rate = 22.0f);

// 不读 ImGuiStorage 的指数逼近。队列里的条目会随帧增删(Toast/Dialog),
// 状态不能挂在窗口存储上, 只能把当前值存在条目自己身上。
inline float EaseTo(float& v, float target, float rate, float dt)
{
    v += (target - v) * (1.0f - expf(-ImMax(dt, 0.0f) * rate));
    if (fabsf(target - v) < 0.004f)
        v = target;
    return v;
}
void   EncodeUtf8(ImWchar c, char* out); // out 至少 4 字节

void DrawBottomBorder(ImDrawList* dl, const ImRect& r, float rounding, ImU32 col, float weight = 1.0f);
void DrawFocusRing(const ImRect& r, float rounding);
void PreLabel(const char* label); // 标签置于控件上方(WinUI Header 模式)

// 组装 "##prefix_label" 隐藏 id: 标签已由 PreLabel 画在上方, 隐藏原生标签避免右侧重复
inline void HiddenId(char* buf, size_t buf_size, const char* prefix, const char* label)
{
    ImFormatString(buf, buf_size, "##%s_%s", prefix, label ? label : "");
}

// 输入类控件底部: 静态底线 + 聚焦强调线(作用于最近一个 item)
inline void DrawFieldUnderline(bool focused)
{
    const ImVec2 p = ImGui::GetItemRectMin(), m = ImGui::GetItemRectMax();
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const float r = Sc(g_metrics.CornerRadius);
    dl->AddLine(ImVec2(p.x + r, m.y - 1.0f), ImVec2(m.x - r, m.y - 1.0f),
                U32(g_palette.ControlBorderBottom), ImMax(1.0f, Sc(1.0f)));
    if (focused)
        dl->AddLine(ImVec2(p.x + r, m.y - Sc(2.0f) + 0.5f), ImVec2(m.x - r, m.y - Sc(2.0f) + 0.5f),
                    U32(g_palette.Accent), ImMax(1.5f, Sc(2.0f)));
}

} // namespace Detail
} // namespace Fluent

#endif // IM_FLUENT_INTERNAL_H
