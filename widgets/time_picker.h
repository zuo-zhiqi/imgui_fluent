// widgets/time_picker.h - 时间选择器(字段 + 时/分/秒滚轮弹层)
#ifndef IM_FLUENT_WIDGET_TIME_PICKER_H
#define IM_FLUENT_WIDGET_TIME_PICKER_H

namespace Fluent {

// 点击字段展开弹层, 用三列(或两列, 不需要秒时 second 传 nullptr)Roller 选择时间。
// hour 夹到 0..23, minute/second 夹到 0..59。返回 true 表示本次调用改变了时间。
IMGUI_API bool TimePicker(const char* label, int* hour, int* minute, int* second = nullptr);

} // namespace Fluent
#endif
