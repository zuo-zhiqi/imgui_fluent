// widgets/text.h - WinUI Type Ramp 文字层级(TextBlock)
#ifndef IM_FLUENT_WIDGET_TEXT_H
#define IM_FLUENT_WIDGET_TEXT_H
namespace Fluent {

// PushFont/PopFont 的封装: 按 Type Ramp 缩放当前字体
IMGUI_API void PushText(TextVariant variant);
IMGUI_API void PopText();
IMGUI_API void Text(TextVariant variant, const char* fmt, ...) IM_FMTARGS(2);                     // TextPrimary 色
IMGUI_API void ColoredText(TextVariant variant, const ImVec4& col, const char* fmt, ...) IM_FMTARGS(3);
IMGUI_API void TextBody(const char* fmt, ...) IM_FMTARGS(1);
IMGUI_API void TextCaption(const char* fmt, ...) IM_FMTARGS(1);
IMGUI_API void TextSubtitle(const char* fmt, ...) IM_FMTARGS(1);
IMGUI_API void TextTitle(const char* fmt, ...) IM_FMTARGS(1);
IMGUI_API void TextDisplay(const char* fmt, ...) IM_FMTARGS(1);

} // namespace Fluent
#endif
