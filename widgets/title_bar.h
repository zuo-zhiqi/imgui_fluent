// widgets/title_bar.h - WinUI 3 风格自绘标题栏
//
// 本文件只负责"画"和"哪三个按钮被点了", 全部走 ImGui, 不碰任何平台头文件。
// 让标题栏变成可拖动/双击最大化/贴边吸附、把缩放边框留给系统, 需要平台侧配合:
// Win32 下用 platform/win32_title_bar.h(它靠这里导出的命中矩形做 WM_NCHITTEST)。
#ifndef IM_FLUENT_WIDGET_TITLE_BAR_H
#define IM_FLUENT_WIDGET_TITLE_BAR_H

namespace Fluent {

struct TitleBarConfig {
    const char* title         = nullptr; // 标题文本, NULL 则只画按钮
    ImWchar     icon          = 0;       // 左侧应用图标字形(Segoe 图标字体码点), 0 = 不画
    bool        show_minimize = true;
    bool        show_maximize = true;    // 关掉即得到固定尺寸窗口(按钮仍会按系统状态画还原)
    bool        show_close    = true;
};

struct TitleBarEvents {
    bool minimize        = false;
    bool toggle_maximize = false; // 最大化与还原都算这一个, 由调用方决定 ShowWindow 用哪个动作
    bool close           = false;
};

// 标题栏高度(像素, 已乘窗口 DPI)。平台层与内容布局都要按它留位置。
IMGUI_API float TitleBarHeight();

// 系统窗口是否处于最大化: 决定第三个按钮画"最大化"还是"还原"。
// Win32 平台层在 WM_SIZE 里自动同步; 接别的后端时需要自己调。
IMGUI_API void TitleBarSetMaximized(bool maximized);
IMGUI_API bool TitleBarIsMaximized();

// 命中矩形, 用的是 ImGui 坐标系(即绘制时主视口 vp->Pos 所在的那套坐标)。
// 注意它不一定等于 OS 屏幕坐标: 没开多视口时后端把主视口原点留在客户区左上角 (0,0),
// 平台层做 WM_NCHITTEST 时要先把屏幕点换算过来。未启用的按钮 min/max 重合, 判定时自然落空。
struct TitleBarHits {
    bool   valid;
    ImVec2 bar_min, bar_max;             // 整条标题栏
    ImVec2 min_min, min_max;             // 最小化
    ImVec2 max_min, max_max;             // 最大化 / 还原
    ImVec2 close_min, close_max;         // 关闭
};

// 本帧(或上一帧)画过标题栏则填 out 并返回 true; 没画过返回 false。
IMGUI_API bool TitleBarGetHits(TitleBarHits* out);

// 每帧在客户区顶部画一条标题栏(独立 ImGui 窗口: 不可移动、不可缩放、不抢前置)。
IMGUI_API void TitleBar(const TitleBarConfig& cfg, TitleBarEvents* out_events = nullptr);

} // namespace Fluent
#endif
