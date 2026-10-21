// widgets/lcd_number.h - 七段数码管数字显示
#ifndef IM_FLUENT_WIDGET_LCD_NUMBER_H
#define IM_FLUENT_WIDGET_LCD_NUMBER_H

namespace Fluent {

// 以七段数码管样式显示 value: digits 为整数位数, decimals 为小数位数,
// height<=0 时用 42 逻辑像素。超出位数容量时显示一排横线(溢出), 不会裁掉高位。
// 纯显示控件, 不接收输入。
IMGUI_API void LCDNumber(const char* label, double value, int digits = 8, int decimals = 1,
                         float height = 0.0f);

} // namespace Fluent
#endif
