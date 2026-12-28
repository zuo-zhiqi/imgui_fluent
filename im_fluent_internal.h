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

// 图标字体里是否真的有这个码点(1.93 的字形查询挂在 ImFontBaked 上)
inline bool IconFontHasGlyph(ImWchar glyph, float font_size)
{
    if (g_icon_font == nullptr)
        return false;
    ImFontBaked* baked = g_icon_font->GetFontBaked(font_size);
    return baked != nullptr && baked->FindGlyphNoFallback(glyph) != nullptr;
}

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
    static constexpr int   kBucketCount  = 1024;  // 2 的幂, 大于 kMaxSlots 的两倍
    static constexpr float kIdleExpire   = 2.0f;  // 空闲即"这一帧没被画到", 此时值早已收敛, 丢弃无损
    static constexpr float kPruneInterval = 0.5f; // 回收最多每 0.5 秒扫一遍, 不在每帧做

    ImVector<AnimSlot> Slots;
    ImVector<int>      Buckets;   // 开放寻址哈希: 键 -> Slots 下标; 空桶为 -1
    ImGuiContext*      ctx        = nullptr;
    float              next_prune = 0.0f;
    float              last_now   = -1.0f;  // 上次看到的 ImGui 时间, 用于识别时间倒退(= 换了上下文)

    float Ease(ImGuiID key, float target, float rate, float now);
    void  Prune(float now);
    void  Reset();
    int   FindSlot(ImGuiID key) const;
    void  RebuildBuckets();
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

// 返回 p 指向的 UTF-8 码点的字节数(最多 4, 不会越过 NUL; 非法首字节按 1 字节处理)。
inline int Utf8CharLen(const char* p)
{
    const unsigned char c = (unsigned char)*p;
    if (c < 0x80) return 1;
    int len = 1;
    if ((c & 0xE0) == 0xC0) len = 2;
    else if ((c & 0xF0) == 0xE0) len = 3;
    else if ((c & 0xF8) == 0xF0) len = 4;
    const char* q = p + 1;
    while (--len > 0 && *q != '\0')
        q++;
    return (int)(q - p);
}

// 原地整理 UTF-8: 去掉末尾不完整的序列并跳过非法字节(ImStrncpy 按字节截断后调用)。
void Utf8Truncate(char* s);

// 按像素宽度断行(拉丁词 / 单个宽字符 / 空格)。返回行数(至少 0), 行起点写入
// out_starts(可为 nullptr), 超出 max_out 的行只计数不记录。Toast 与 MessageBar 共用。
int WrapTextLines(const char* text, float wrap_w, const char** out_starts, int max_out);

void DrawBottomBorder(ImDrawList* dl, const ImRect& r, float rounding, ImU32 col, float weight = 1.0f);
void DrawFocusRing(const ImRect& r, float rounding);
// 不检查 IsItemFocused 的焦点环绘制: 调用方已自行判断某个非"最后一项"的按钮获得焦点时使用。
void DrawFocusRingAt(const ImRect& r, float rounding);

// 在 popup 窗口内部调用: 本帧若点击了弹层外部(且不在 ignore_rect 内), 立刻 CloseCurrentPopup()。
// 不依赖弹层是否取得焦点, 修复 NoFocusOnAppearing 的弹层在父窗口已聚焦时点空白关不掉的问题。
inline bool ClosePopupOnOutsideClick(const ImRect* ignore_rect = nullptr)
{
    if (!ImGui::IsMouseClicked(ImGuiMouseButton_Left) && !ImGui::IsMouseClicked(ImGuiMouseButton_Right))
        return false;
    if (ignore_rect != nullptr && ignore_rect->Contains(ImGui::GetMousePos()))
        return false;
    if (ImGui::IsWindowHovered(ImGuiHoveredFlags_ChildWindows))
        return false;
    ImGui::CloseCurrentPopup();
    return true;
}

// 覆盖层控件(在 Dummy 占好的区域上叠按钮)画完后恢复布局光标: 先把 CursorMaxPos 推到目标
// 位置再 SetCursorScreenPos, 避免 ImGui 的 "SetCursorPos to extend window boundaries" 断言。
inline void RestoreCursorAfterOverlay(const ImVec2& pos)
{
    ImGuiWindow* window = ImGui::GetCurrentWindow();
    window->DC.CursorMaxPos.x = ImMax(window->DC.CursorMaxPos.x, pos.x);
    window->DC.CursorMaxPos.y = ImMax(window->DC.CursorMaxPos.y, pos.y);
    ImGui::SetCursorScreenPos(pos);
}

// 居中画一个图标字形。优先用图标字体的字形; 字体缺失(或字体里没有该码点)时画矢量简图,
// 而不是让 ImGui 把私有区码点退化成 '?' 方框。r 是图标可占用的区域, font_size 是字体路径
// 使用的字号(矢量退化按它和 r 的短边取一个比例, 不会撑满整个控件)。
void DrawIconGlyph(const ImRect& r, ImWchar glyph, ImU32 col, float font_size);
// 展开/折叠箭头: anim=0 向右(ChevronRight), anim=1 向下(ChevronDown), 中间交叉淡入。
// 使用图标字体(缺失时走 DrawIconVector 的宽人字形退化), 与分页/IconButton 的箭头观感一致。
void DrawExpandChevron(const ImRect& r, float anim, ImU32 col, float font_size);

void PreLabel(const char* label); // 标签置于控件上方(WinUI Header 模式)

// ---- 可编辑字段的编辑态对齐 ----
// Drag* 静止时把数值居中绘制, 而原生临时输入框一律从左侧排版。编辑期间把
// FramePadding.x 换成让文本落在原对齐位置的量, 进入编辑时版面就不会跳。
enum class FieldAlign { Left, Center, Right };

// 与 ImGui 临时输入框相同的取值格式化: 去掉 fmt 里的装饰文字后格式化, 再去掉
// 首尾空白。编辑第一帧还没有 InputTextState 时用它估算输入文本的宽度。
inline void FormatNumericText(char* buf, size_t buf_size, ImGuiDataType type, const void* value, const char* fmt)
{
    const ImGuiDataTypeInfo* info = ImGui::DataTypeGetInfo(type);
    char fmt_buf[32];
    const char* effective = ImParseFormatTrimDecorations(fmt ? fmt : info->PrintFmt, fmt_buf, IM_COUNTOF(fmt_buf));
    if (effective[0] == '\0')
        effective = info->PrintFmt;
    ImGui::DataTypeFormatString(buf, (int)buf_size, type, value, effective);
    ImStrTrimBlanks(buf);
}

inline bool EditableFieldActivating(ImGuiID id, const ImRect& frame_bb)
{
    ImGuiContext& g = *ImGui::GetCurrentContext();
    if (g.ActiveId == id || g.NavActivateId == id || ImGui::TempInputIsActive(id))
        return true;
    if (!ImGui::IsWindowHovered(ImGuiHoveredFlags_ChildWindows))
        return false;
    if (!ImGui::IsMouseHoveringRect(frame_bb.Min, frame_bb.Max))
        return false;
    const ImGuiIO& io = g.IO;
    return io.MouseClicked[0] || io.MouseClickedCount[0] >= 2;
}

inline float EditableFieldPadX(ImGuiID id, float frame_width, const char* fallback_text, float base_pad_x, FieldAlign align)
{
    if (align == FieldAlign::Left)
        return base_pad_x;
    ImGuiContext& g = *ImGui::GetCurrentContext();
    const char* text = fallback_text;
    if (g.ActiveId == id || ImGui::TempInputIsActive(id))
        if (const ImGuiInputTextState* state = ImGui::GetInputTextState(id))
            if (state->TextA.Data != NULL)
                text = state->TextA.Data; // 编辑中按实际输入内容重新对准
    const float text_w = (text && text[0]) ? ImGui::CalcTextSize(text).x : 0.0f;
    const float free_w = ImMax(0.0f, frame_width - text_w);
    const float pad = (align == FieldAlign::Right) ? free_w - base_pad_x : free_w * 0.5f;
    return ImMax(base_pad_x, pad);
}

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
