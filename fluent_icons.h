// fluent_icons.h - Segoe Fluent Icons / Segoe MDL2 Assets 字形码点常量
//
// 这里只收录名称与码点都能确定的常用字形(取自 WinUI 官方 Symbol 对照表)。
// 需要表外的字形时直接把码点当 ImWchar 传进 IconButton / NavItem 即可，
// 完整字形表见 Windows SDK 的 Segoe Fluent Icons 文档。
#ifndef IM_FLUENT_ICONS_H
#define IM_FLUENT_ICONS_H

#include "imgui.h" // ImWchar

namespace Fluent {
namespace Icon {

enum : ImWchar {
    None            = 0,      // 不画图标
    GlobalNavButton = 0xE700, // 汉堡菜单
    Add             = 0xE710,
    Cancel          = 0xE711,
    More            = 0xE712,
    Settings        = 0xE713,
    Search          = 0xE721,
    Refresh         = 0xE72C,
    ChevronDown     = 0xE70D,
    ChevronUp       = 0xE70E,
    ChevronLeft     = 0xE76B,
    ChevronRight    = 0xE76C,
    Delete          = 0xE74D,
    Save            = 0xE74E,
    Play            = 0xE768,
    Pause           = 0xE769,
    Home            = 0xE80F,
    Info            = 0xE946,
    CheckMark       = 0xE73E,
    Warning         = 0xE7BA,
    ErrorBadge      = 0xE783,
    Contact         = 0xE77B,
    Calendar        = 0xE787,
    Mail            = 0xE715,
    // 标题栏按钮(Segoe MDL2 的 Chrome* 一组)
    ChromeMinimize  = 0xE921,
    ChromeMaximize  = 0xE922,
    ChromeRestore   = 0xE923,
    ChromeClose     = 0xE8BB,
};

} // namespace Icon
} // namespace Fluent

#endif // IM_FLUENT_ICONS_H
