// widgets/settings_card.h - 声明式 SettingsCard 设置行
#ifndef IM_FLUENT_WIDGET_SETTINGS_CARD_H
#define IM_FLUENT_WIDGET_SETTINGS_CARD_H

namespace Fluent {

// 自定义右侧内容的设置卡片: 左侧画标题/描述, 返回 true 时调用方在右侧列里画自己的控件
// (按钮/下拉框/滑块等), 然后必须调用 EndSettingsCard(); 返回 false 时也要调 EndSettingsCard()。
//   例:
//     if (Fluent::BeginSettingsCard("theme", "主题", "切换深色/浅色")) {
//         ImGui::PushItemWidth(160); Fluent::Combo("##theme_combo", ...); ImGui::PopItemWidth();
//     }
//     Fluent::EndSettingsCard();
IMGUI_API bool BeginSettingsCard(const char* id, const char* title, const char* description = nullptr);
IMGUI_API void EndSettingsCard();

// 一步式设置卡片: 右侧是按钮(action_label 为空时只显示标题/描述, 返回 false)。
// 返回 true 表示按钮被点击。variant 控制按钮样式(通常 Standard/Subtle)。
IMGUI_API bool SettingsCard(const char* id, const char* title, const char* description = nullptr,
                            const char* action_label = nullptr,
                            ButtonVariant variant = ButtonVariant::Standard);

// 一步式设置卡片: 右侧是 ToggleSwitch。返回 true 表示开关值发生变化。
IMGUI_API bool SettingsCardToggle(const char* id, const char* title, const char* description,
                                  bool* value);

} // namespace Fluent
#endif
