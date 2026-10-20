// widgets/card.h - WinUI Card / SettingsCard 容器
#ifndef IM_FLUENT_WIDGET_CARD_H
#define IM_FLUENT_WIDGET_CARD_H
namespace Fluent {
// 圆角卡片。返回的 bool 仅供与 EndCard 配对，可忽略。
IMGUI_API bool BeginCard(const char* str_id);
IMGUI_API void EndCard();
} // namespace Fluent
#endif
