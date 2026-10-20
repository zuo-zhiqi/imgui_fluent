// platform/win32_title_bar.h - 自绘标题栏的 Win32 接线
//
// 只有 Win32 后端需要它; 因为它会拉进 windows.h, 所以 im_fluent.h 不汇总, 按需单独包含。
//
//   #include "platform/win32_title_bar.h"
//
//   HWND hwnd = CreateWindowW(..., WS_OVERLAPPEDWINDOW, ...);   // 样式照常给全
//   Fluent::Win32TitleBarInstall(hwnd);                         // 建窗后调一次
//
//   LRESULT WINAPI WndProc(HWND h, UINT m, WPARAM w, LPARAM l) {
//       if (ImGui_ImplWin32_WndProcHandler(h, m, w, l)) return true;
//       LRESULT handled;
//       if (Fluent::Win32TitleBarWndProc(h, m, w, l, &handled)) return handled;
//       ... 自己的 WM_SIZE / WM_DESTROY ...
//   }
//
//   // 每帧(在 NewFrame 之后): Fluent::TitleBar(cfg, &ev); 见 widgets/title_bar.h
#ifndef IM_FLUENT_PLATFORM_WIN32_TITLE_BAR_H
#define IM_FLUENT_PLATFORM_WIN32_TITLE_BAR_H

#ifdef _WIN32

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include "im_fluent.h"

namespace Fluent {

// 把系统非客户区压成 0(标题栏和边框都不再画), 但保留 WS_THICKFRAME/WS_MINIMIZEBOX/WS_MAXIMIZEBOX:
// 缩放、贴边吸附、任务栏预览、Win11 的圆角与阴影都依赖这些样式。
// 建窗后调用一次即可, 窗口样式会被就地补齐。
IMGUI_API bool Win32TitleBarInstall(HWND hwnd);

// 处理 WM_NCCALCSIZE(去掉非客户区)、WM_NCHITTEST(标题栏带 → HTCAPTION, 按钮带 → HTCLIENT,
// 边缘 → 各缩放码)并在 WM_SIZE 里同步最大化状态。
// 返回 true 表示消息已消费(值写在 *out); WM_SIZE 一律返回 false, 让调用方继续重建交换链。
IMGUI_API bool Win32TitleBarWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam, LRESULT* out);

} // namespace Fluent

#endif // _WIN32
#endif // IM_FLUENT_PLATFORM_WIN32_TITLE_BAR_H
