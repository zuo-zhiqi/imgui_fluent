// widgets/repeat_button.h - 长按连发按钮(WinUI RepeatButton)
#ifndef IM_FLUENT_WIDGET_REPEAT_BUTTON_H
#define IM_FLUENT_WIDGET_REPEAT_BUTTON_H

namespace Fluent {

// 长按连发按钮: 按下立即返回 true, 按住超过 delay 秒后每 interval 秒再次返回 true。
// 外形/变体与 Fluent::Button 一致。松开后计时复位。
IMGUI_API bool RepeatButton(const char* label, ButtonVariant variant = ButtonVariant::Standard,
                            float delay = 0.4f, float interval = 0.08f);
IMGUI_API bool RepeatButtonEx(const char* label, ButtonVariant variant, const ImVec2& size_arg,
                              float delay = 0.4f, float interval = 0.08f);

} // namespace Fluent
#endif
