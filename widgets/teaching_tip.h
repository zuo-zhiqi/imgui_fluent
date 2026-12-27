// widgets/teaching_tip.h - 引导气泡(WinUI TeachingTip 观感)
#ifndef IM_FLUENT_WIDGET_TEACHING_TIP_H
#define IM_FLUENT_WIDGET_TEACHING_TIP_H

namespace Fluent {

// 指向 target_screen_pos(目标控件的屏幕坐标)的引导气泡: 自动放在目标上方/下方并夹在工作区内。
// is_open 为必填, 由调用方保存开关; 点右上角关闭按钮或点击气泡外部会把它置 false。
// action_label 非空时底部显示强调按钮, close_label 非空时显示次要按钮; 返回 true 表示
// 本帧操作按钮被点击。nil 的 close_label 仍可用右上角 X 关闭。
// 注意: 这是 popup 窗口, 请在目标控件所在窗口的 Begin/End 之内调用(与 CalendarPicker 相同)。
IMGUI_API bool TeachingTip(const char* id, bool* is_open, const char* title, const char* body,
                           const ImVec2& target_screen_pos, const char* action_label = nullptr,
                           const char* close_label = nullptr);

} // namespace Fluent
#endif
