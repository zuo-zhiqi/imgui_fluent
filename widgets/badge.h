// widgets/badge.h - WinUI InfoBar 式小胶囊标签
#ifndef IM_FLUENT_WIDGET_BADGE_H
#define IM_FLUENT_WIDGET_BADGE_H
namespace Fluent {
// 信息小胶囊，bg 传 0 则用强调色
IMGUI_API void Badge(const char* text, const ImVec4& bg = ImVec4(0, 0, 0, 0));
} // namespace Fluent
#endif
