// im_fluent.h - WinUI 3 / Fluent Design 风格的 Dear ImGui 控件库(总入口)
//
// 针对 ImGui 1.93.0 (docking 分支, IMGUI_VERSION_NUM 19300) 实现。
//
// 目录结构(一个控件一个文件):
//   fluent/im_fluent.h            本文件: 公共类型 + 汇总包含 widgets/*.h
//   fluent/im_fluent_internal.h   库内部共享辅助(不面向使用者)
//   fluent/im_fluent_core.cpp     全局状态 / ApplyTheme / LoadFonts
//   fluent/fluent_icons.h         Segoe 图标字形码点常量
//   fluent/settings.h/.cpp        JSON 设置持久化
//   fluent/widgets/<控件>.h/.cpp  各控件的声明与实现
//   fluent/platform/win32_title_bar.h/.cpp
//                                 自绘标题栏的 Win32 接线(会拉进 windows.h, 故不在此汇总)
//   fluent/tests/                 无渲染器单元测试(ctest: fluent_tests)
//   fluent/tools/                 截图 / 像素比对 / 交互冒烟(PowerShell)
//   fluent/docs/zh-CN/            中文文档(上手 / API 总览 / 演示说明)
//
// 构建: 本目录带 CMakeLists.txt, 链接 fluent::fluent 即可(见 fluent/CMakeLists.txt 注释)。
// 用法:
//   #include "im_fluent.h"
//   Fluent::ApplyTheme(true);                 // 深色主题
//   if (Fluent::Button("Save", Fluent::ButtonVariant::Accent)) { ... }
//
// 所有控件遵循 ImGui 惯例: 交互触发时返回 true。

#ifndef IM_FLUENT_H
#define IM_FLUENT_H

#include "imgui.h"
#include "fluent_icons.h"

namespace Fluent {

// ----------------------------------------------------------------- 类型 ----

enum class ButtonVariant { Standard, Accent, Subtle, Hyperlink };
enum class TextVariant  { Caption, Body, BodyStrong, Subtitle, Title, Display, Count };

// WinUI 色彩令牌(未做 alpha 合成的源色)，控件在悬停/按压动画中混合使用
struct Palette {
    ImVec4 TextPrimary;         // TextFillColorPrimary
    ImVec4 TextSecondary;       // TextFillColorSecondary
    ImVec4 TextTertiary;        // TextFillColorTertiary
    ImVec4 TextOnAccent;        // TextOnAccentFillColorPrimary
    ImVec4 Accent;              // AccentFillColorDefault
    ImVec4 AccentHover;
    ImVec4 AccentPressed;
    ImVec4 AccentText;          // AccentTextFillColorPrimary(超链接/强调文字)
    ImVec4 ControlFill;         // ControlFillColorDefault(标准按钮底)
    ImVec4 ControlFillHover;
    ImVec4 ControlFillPressed;
    ImVec4 ControlFillDisabled;
    ImVec4 SelectionFill;       // SolidFillColorSecondary(导航/列表选中底色, 不能等同所在层级的背景)
    ImVec4 SubtleHover;         // SubtleFillColorSecondary(悬停叠加层)
    ImVec4 SubtlePressed;
    ImVec4 ControlBorder;       // ControlStrokeColorDefault
    ImVec4 ControlBorderBottom; // 底部加粗描边(WinUI 按钮的立体感来源)
    ImVec4 CardBackground;      // CardBackgroundFillColorDefault
    ImVec4 CardBorder;          // CardStrokeColorDefault
    ImVec4 Surface;             // 滑块滑珠填充等
    ImVec4 Divider;             // DividerStrokeColorDefault
    ImVec4 FocusBorder;         // FocusStroke
    ImVec4 SliderTrack;         // 滑块未填充段
    ImVec4 Success;             // SystemFillColorSuccess
    ImVec4 Warning;             // SystemFillColorCaution
    ImVec4 Error;               // SystemFillColorCritical
    ImVec4 Info;                // SystemFillColorSolidNeutral(通知/提示中性强调)
};

// WinUI 度量(逻辑像素，未乘 DPI)
struct Metrics {
    float ControlHeight       = 32.0f;  // 按钮/输入框默认高度
    float SmallHeight         = 24.0f;
    float CornerRadius        = 4.0f;   // 控件圆角
    float OverlayCornerRadius = 8.0f;   // 弹出层/卡片圆角
    float ButtonPadX          = 11.0f;  // 按钮水平内边距
    float CheckSize           = 20.0f;  // CheckBox / RadioButton 方框尺寸
    float SwitchW             = 40.0f;  // ToggleSwitch 轨道
    float SwitchH             = 20.0f;
    float SliderThumbRadius   = 10.0f;  // 滑块滑珠半径(常态)
    float SliderTrackHeight   = 4.0f;
    float ProgressHeight      = 4.0f;   // ProgressBar 高度
    float IconSize            = 16.0f;  // IconButton 字形大小
    float ToastWidth          = 360.0f; // Toast 卡片宽度
    float DialogWidth         = 420.0f; // ContentDialog 宽度
};

extern IMGUI_API Palette g_palette;
extern IMGUI_API Metrics g_metrics;

// ----------------------------------------------------------------- 主题 ----

// 安装 WinUI 3 主题(同时改写 ImGuiStyle 与 Fluent 调色板)。dark=false 为浅色。
// 原生 ImGui 控件(菜单/表格/选项卡/树/滚动条等)的配色与圆角也在此处统一为 Fluent 观感。
IMGUI_API void ApplyTheme(bool dark);

// 把当前 g_palette(宿主可能已覆盖 Accent/TextPrimary/CardBackground 等)重新同步到
// ImGuiStyle.Colors。宿主自定义配色时: ApplyTheme(dark) -> 改 g_palette -> 调本函数。
IMGUI_API void SyncStyleFromPalette();

// 字体配置: 四个路径都为 nullptr 时按平台自动探测系统字体(Windows: Segoe UI / 微软雅黑 /
// Segoe Fluent Icons; Linux: Noto Sans / DejaVu + Noto CJK / 文泉驿; macOS: 系统字体)。
// 也可用环境变量 FLUENT_FONT / FLUENT_FONT_BOLD / FLUENT_FONT_CJK / FLUENT_FONT_ICONS 覆盖。
struct FontConfig {
    const char* text      = nullptr;  // 常规字体(拉丁)
    const char* text_bold = nullptr;  // 半粗/粗体字体, 找不到时退回常规字体
    const char* cjk       = nullptr;  // 中文字体, with_cjk=false 时忽略
    const char* icons     = nullptr;  // 图标字体(Segoe Fluent Icons / MDL2 等)
    bool        with_cjk  = true;
    float       base_size = 16.0f;
};

// 加载基础字体并把 FontSizeBase 设为 base_size。
// with_cjk=true 时合并中文字体; 图标字体加载成功则供 IconButton / 树形箭头 / NumberBox 按钮使用。
// 字体缺失返回 false(不 assert)。
IMGUI_API bool LoadFonts(float base_size = 16.0f, bool with_cjk = true);
IMGUI_API bool LoadFonts(const FontConfig& cfg);
IMGUI_API ImFont* GetIconFont(); // 可能为 nullptr

// ----------------------------------------------------------------- 动画 ----

// 悬停/按压/选中这类标量动画的中间值存在库内的一张定长表里(im_fluent_core.cpp)。
// 空闲通道会被自动回收, 条目数有硬上限, 因此内存有界。下面两个接口供测试与调试。
IMGUI_API int  AnimationStateCount();   // 当前存活的动画通道数
IMGUI_API void ResetAnimationStates();  // 全部丢弃(销毁/重建 ImGui 上下文之间可选调用)

} // namespace Fluent

// ------------------------------------------------- 各控件声明(一控件一文件) ----

#include "widgets/text.h"
#include "widgets/button.h"
#include "widgets/split_button.h"
#include "widgets/image.h"
#include "widgets/person_picture.h"
#include "widgets/animated_icon.h"
#include "widgets/checkbox.h"
#include "widgets/radio_button.h"
#include "widgets/toggle_switch.h"
#include "widgets/slider.h"
#include "widgets/progress.h"
#include "widgets/input_text.h"
#include "widgets/input_number.h"
#include "widgets/drag.h"
#include "widgets/combo.h"
#include "widgets/color_edit.h"
#include "widgets/list_box.h"
#include "widgets/list_view.h"
#include "widgets/rating_control.h"
#include "widgets/range_slider.h"
#include "widgets/selectable.h"
#include "widgets/nav_pane.h"
#include "widgets/tree.h"
#include "widgets/tabs.h"
#include "widgets/selector_bar.h"
#include "widgets/menu.h"
#include "widgets/table.h"
#include "widgets/expander.h"
#include "widgets/plot.h"
#include "widgets/card.h"
#include "widgets/settings_card.h"
#include "widgets/skeleton.h"
#include "widgets/splitter.h"
#include "widgets/separator.h"
#include "widgets/smooth_scroll.h"
#include "widgets/badge.h"
#include "widgets/tooltip.h"
#include "widgets/teaching_tip.h"
#include "widgets/toast.h"
#include "widgets/info_bar.h"
#include "widgets/message_bar.h"
#include "widgets/dialog.h"
#include "widgets/title_bar.h"
#include "widgets/breadcrumb.h"
#include "widgets/flow_layout.h"
#include "widgets/status_bar.h"
#include "widgets/tool_bar.h"
#include "widgets/command_bar.h"
#include "widgets/multi_combo.h"
#include "widgets/chips.h"
#include "widgets/suggest_box.h"
#include "widgets/key_binder.h"
#include "widgets/calendar_picker.h"
#include "widgets/roller.h"
#include "widgets/time_picker.h"
#include "widgets/pips_pager.h"
#include "widgets/repeat_button.h"
#include "widgets/lcd_number.h"
#include "settings.h"

#endif // IM_FLUENT_H
