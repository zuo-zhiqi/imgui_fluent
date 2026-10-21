// widgets/calendar_picker.h - 日期选择框(点击展开月历)
#ifndef IM_FLUENT_WIDGET_CALENDAR_PICKER_H
#define IM_FLUENT_WIDGET_CALENDAR_PICKER_H

namespace Fluent {

// 点击输入框展开一个 WinUI 风格的月历弹层, 选中某天后写回 year/month/day(1-12 / 1-31)
// 并返回 true。星期以周一为一周起点, 今天带描边、当前选中日填充强调色。
// 传入的日期非法时会被夹到合法范围。
IMGUI_API bool CalendarPicker(const char* label, int* year, int* month, int* day);

} // namespace Fluent
#endif
