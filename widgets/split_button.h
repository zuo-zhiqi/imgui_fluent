// widgets/split_button.h - WinUI DropDownButton / SplitButton / ToggleSplitButton
#ifndef IM_FLUENT_WIDGET_SPLIT_BUTTON_H
#define IM_FLUENT_WIDGET_SPLIT_BUTTON_H

namespace Fluent {

enum class SplitButtonPart { None, Primary, Menu };

// 整块按钮带右侧下拉箭头, 点击任意位置返回 true(随后由调用方 OpenPopup)。
IMGUI_API bool DropDownButton(const char* label, ButtonVariant variant = ButtonVariant::Standard,
                              ImWchar glyph = 0);

// 左半主操作 + 右半下拉菜单。返回本帧被点击的部分, 未点击为 None。
// 下拉部分需要调用方在返回 Menu 时自己 OpenPopup。
IMGUI_API SplitButtonPart SplitButton(const char* label, ButtonVariant variant = ButtonVariant::Standard,
                                      ImWchar glyph = 0);

// 主操作是开关的 SplitButton: 点主区域翻转 *value(返回 Primary), 点右半返回 Menu。
IMGUI_API SplitButtonPart ToggleSplitButton(const char* label, bool* value, ImWchar glyph = 0);

} // namespace Fluent
#endif
