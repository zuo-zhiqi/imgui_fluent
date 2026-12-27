// widgets/lcd_number.cpp - 七段数码管数字显示实现
#include "im_fluent_internal.h"
#include <stdio.h>
#include <string.h>

namespace Fluent {
using namespace Detail;

namespace {

enum SegmentBit
{
    SegA = 1 << 0, // 上
    SegB = 1 << 1, // 右上
    SegC = 1 << 2, // 右下
    SegD = 1 << 3, // 下
    SegE = 1 << 4, // 左下
    SegF = 1 << 5, // 左上
    SegG = 1 << 6, // 中
};

const unsigned char kDigitSegments[10] =
{
    SegA | SegB | SegC | SegD | SegE | SegF,        // 0
    SegB | SegC,                                    // 1
    SegA | SegB | SegG | SegE | SegD,               // 2
    SegA | SegB | SegG | SegC | SegD,               // 3
    SegF | SegG | SegB | SegC,                      // 4
    SegA | SegF | SegG | SegC | SegD,               // 5
    SegA | SegF | SegG | SegE | SegC | SegD,        // 6
    SegA | SegB | SegC,                             // 7
    SegA | SegB | SegC | SegD | SegE | SegF | SegG, // 8
    SegA | SegB | SegC | SegD | SegF | SegG,        // 9
};

void Capsule(ImDrawList* dl, const ImVec2& a, const ImVec2& b, ImU32 col, float t)
{
    dl->AddLine(a, b, col, t);
    dl->AddCircleFilled(a, t * 0.5f, col, 8);
    dl->AddCircleFilled(b, t * 0.5f, col, 8);
}

void DrawDigit(ImDrawList* dl, const ImVec2& p, float w, float h, float t, unsigned char mask,
               ImU32 on_col, ImU32 off_col)
{
    const float x0 = p.x, y0 = p.y, x1 = p.x + w, y1 = p.y + h;
    const float ym = (y0 + y1) * 0.5f;
    const ImVec2 a(x0 + t * 0.9f, y0 + t * 0.5f), b(x1 - t * 0.9f, y0 + t * 0.5f);
    const ImVec2 g(x0 + t * 0.9f, ym),            g2(x1 - t * 0.9f, ym);
    const ImVec2 d(x0 + t * 0.9f, y1 - t * 0.5f), d2(x1 - t * 0.9f, y1 - t * 0.5f);
    const ImVec2 f(x0 + t * 0.5f, y0 + t * 0.9f), f2(x0 + t * 0.5f, ym - t * 0.7f);
    const ImVec2 hb(x1 - t * 0.5f, y0 + t * 0.9f), hb2(x1 - t * 0.5f, ym - t * 0.7f);
    const ImVec2 e(x0 + t * 0.5f, ym + t * 0.7f), e2(x0 + t * 0.5f, y1 - t * 0.9f);
    const ImVec2 c(x1 - t * 0.5f, ym + t * 0.7f), c2(x1 - t * 0.5f, y1 - t * 0.9f);

    const struct { unsigned char bit; ImVec2 a, b; } segs[7] =
    {
        { SegA, a, b }, { SegB, hb, hb2 }, { SegC, c, c2 }, { SegD, d, d2 },
        { SegE, e, e2 }, { SegF, f, f2 },   { SegG, g, g2 },
    };
    for (int i = 0; i < 7; i++)
        Capsule(dl, segs[i].a, segs[i].b, (mask & segs[i].bit) ? on_col : off_col, t);
}

} // namespace

void LCDNumber(const char* label, double value, int digits, int decimals, float height)
{
    PreLabel(label);

    digits = ImClamp(digits, 1, 16);
    decimals = ImClamp(decimals, 0, digits);
    // 整数位 + (小数点 + 小数位) + 负号; 负号只在值确实为负时占位
    const int base_capacity = digits + (decimals > 0 ? decimals + 1 : 0);

    char text[64];
    int n = snprintf(text, sizeof(text), "%.*f", decimals, value);
    bool overflow = false;
    if (n < 0)
    {
        text[0] = '\0';
        n = 0;
    }
    const int capacity = base_capacity + (n > 0 && text[0] == '-' ? 1 : 0);
    if (n > capacity)
    {
        overflow = true;
        n = capacity;
        for (int i = 0; i < n; i++)
            text[i] = '-';
        text[n] = '\0';
    }

    const float h = height > 0.0f ? Sc(height) : Sc(42.0f);
    const float pad = Sc(6.0f);
    const float digit_h = ImMax(Sc(12.0f), h - pad * 2.0f);
    const float digit_w = digit_h * 0.56f;
    const float t = ImMax(1.0f, digit_h * 0.11f);
    const float gap = ImMax(1.0f, Sc(2.5f));
    const float dot_w = t * 2.2f;
    float total_w = pad * 2.0f;
    for (int i = 0; i < n; i++)
    {
        const char ch = text[i];
        total_w += (ch == '.') ? dot_w : (ch == '-' ? digit_w * 0.72f : digit_w);
        if (i + 1 < n)
            total_w += gap;
    }

    ImGui::Dummy(ImVec2(total_w, h));
    const ImVec2 p0 = ImGui::GetItemRectMin();
    const ImRect r(p0, p0 + ImVec2(total_w, h));
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const float rounding = Sc(g_metrics.CornerRadius);
    dl->AddRectFilled(r.Min, r.Max, U32(g_palette.CardBackground), rounding);
    dl->AddRect(r.Min + ImVec2(0.5f, 0.5f), r.Max - ImVec2(0.5f, 0.5f),
                U32(g_palette.CardBorder), rounding, 0, ImMax(1.0f, Sc(1.0f)));

    const ImVec4 on4 = Mix(g_palette.Accent, ImVec4(0.45f, 0.98f, 0.85f, 1.0f), 0.45f);
    const ImU32 on_col = U32(on4);
    const ImU32 off_col = U32(WithAlpha(on4, overflow ? 0.10f : 0.055f));

    float x = r.Min.x + pad;
    const float y = r.GetCenter().y - digit_h * 0.5f;
    for (int i = 0; i < n; i++)
    {
        const char ch = text[i];
        if (ch == '.')
        {
            dl->AddCircleFilled(ImVec2(x + dot_w * 0.5f, r.Min.y + h - pad - t * 0.6f),
                                t * 0.85f, on_col, 12);
            x += dot_w + gap;
        }
        else if (ch >= '0' && ch <= '9')
        {
            DrawDigit(dl, ImVec2(x, y), digit_w, digit_h, t, kDigitSegments[ch - '0'], on_col, off_col);
            x += digit_w + gap;
        }
        else if (ch == '-')
        {
            // 负号只亮中间一段
            const float ym = r.GetCenter().y;
            Capsule(dl, ImVec2(x + t, ym), ImVec2(x + digit_w * 0.72f - t, ym), on_col, t);
            x += digit_w * 0.72f + gap;
        }
        else
        {
            x += gap;
        }
    }
}

} // namespace Fluent
