// widgets/text.cpp - Type Ramp 文字层级实现
#include "im_fluent_internal.h"

namespace Fluent {
using namespace Detail;

static_assert((int)TextVariant::Count == 6, "kTextScales 需覆盖全部 TextVariant");
static const float kTextScales[(int)TextVariant::Count] = { 0.75f, 1.0f, 1.0f, 1.25f, 1.75f, 2.5f };

void PushText(TextVariant variant)
{
    const int idx = ImClamp((int)variant, 0, (int)TextVariant::Count - 1);
    const float size = ImGui::GetStyle().FontSizeBase * kTextScales[idx];
    ImFont* font = (variant == TextVariant::BodyStrong && g_font_semibold) ? g_font_semibold : g_font_regular;
    ImGui::PushFont(font, size);
}

void PopText() { ImGui::PopFont(); }

static void ColoredTextV(TextVariant variant, const ImVec4& col, const char* fmt, va_list args)
{
    char buf[512];
    ImFormatStringV(buf, IM_COUNTOF(buf), fmt, args);
    PushText(variant);
    ImGui::PushStyleColor(ImGuiCol_Text, col);
    ImGui::TextUnformatted(buf);
    ImGui::PopStyleColor();
    PopText();
}

void ColoredText(TextVariant variant, const ImVec4& col, const char* fmt, ...)
{
    va_list args; va_start(args, fmt); ColoredTextV(variant, col, fmt, args); va_end(args);
}

void Text(TextVariant variant, const char* fmt, ...)
{
    va_list args; va_start(args, fmt); ColoredTextV(variant, g_palette.TextPrimary, fmt, args); va_end(args);
}

void TextCaption(const char* fmt, ...)   { va_list a; va_start(a, fmt); ColoredTextV(TextVariant::Caption, g_palette.TextSecondary, fmt, a); va_end(a); }
void TextBody(const char* fmt, ...)      { va_list a; va_start(a, fmt); ColoredTextV(TextVariant::Body, g_palette.TextPrimary, fmt, a); va_end(a); }
void TextSubtitle(const char* fmt, ...)  { va_list a; va_start(a, fmt); ColoredTextV(TextVariant::Subtitle, g_palette.TextPrimary, fmt, a); va_end(a); }
void TextTitle(const char* fmt, ...)     { va_list a; va_start(a, fmt); ColoredTextV(TextVariant::Title, g_palette.TextPrimary, fmt, a); va_end(a); }
void TextDisplay(const char* fmt, ...)   { va_list a; va_start(a, fmt); ColoredTextV(TextVariant::Display, g_palette.TextPrimary, fmt, a); va_end(a); }

} // namespace Fluent
