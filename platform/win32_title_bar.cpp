// platform/win32_title_bar.cpp - 去系统非客户区 + 标题栏命中测试
#include "platform/win32_title_bar.h"

#ifdef _WIN32

#include <windowsx.h> // GET_X_LPARAM / GET_Y_LPARAM
#include <dwmapi.h>

#ifndef DWMWA_WINDOW_CORNER_PREFERENCE
#define DWMWA_WINDOW_CORNER_PREFERENCE 33 // Win11 SDK 才定义, 旧 SDK 用数值顶上
#endif

namespace Fluent {
namespace {

// 系统缩放边框的厚度, 命中测试按它把边缘一圈还原成 HTLEFT 等
struct Frame { int cx, cy; };

static Frame QueryFrame()
{
    Frame f;
    // 只有 SM_CXPADDEDBORDER 一个指标, 横竖两向共用
    const int pad = ::GetSystemMetrics(SM_CXPADDEDBORDER);
    f.cx = ::GetSystemMetrics(SM_CXSIZEFRAME) + pad;
    f.cy = ::GetSystemMetrics(SM_CYSIZEFRAME) + pad;
    if (f.cx <= 0) f.cx = 8;
    if (f.cy <= 0) f.cy = 8;
    return f;
}

// 点是否落在矩形内(右/下为开区间)。两边都传同一套坐标, 调用方负责换算
static bool PtIn(const ImVec2& a, const ImVec2& b, LONG x, LONG y)
{
    return x >= (LONG)a.x && x < (LONG)b.x && y >= (LONG)a.y && y < (LONG)b.y;
}

} // namespace

bool Win32TitleBarInstall(HWND hwnd)
{
    if (hwnd == NULL)
        return false;
    const LONG_PTR st = ::GetWindowLongPtrW(hwnd, GWL_STYLE);
    ::SetWindowLongPtrW(hwnd, GWL_STYLE, st | WS_THICKFRAME | WS_MINIMIZEBOX | WS_MAXIMIZEBOX);
    ::SetWindowPos(hwnd, NULL, 0, 0, 0, 0,
                   SWP_FRAMECHANGED | SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);

    // 客户区铺满整个窗口后, DWM 不再按系统边框自动切圆角, 角落里就只剩方形填充。
    // 显式请求 Win11 的圆角; Win10 不认识这个属性, 调用失败但无害。
    const int corner = 2; // DWMWCP_ROUND
    ::DwmSetWindowAttribute(hwnd, DWMWA_WINDOW_CORNER_PREFERENCE, &corner, sizeof(corner));

    TitleBarSetMaximized(::IsZoomed(hwnd) != 0);
    return true;
}

bool Win32TitleBarWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam, LRESULT* out)
{
    switch (msg)
    {
    case WM_NCCALCSIZE:
        if (wParam == FALSE || lParam == 0)
        {
            *out = 0;
            return true;
        }
        {
            NCCALCSIZE_PARAMS* nc = reinterpret_cast<NCCALCSIZE_PARAMS*>(lParam);
            if (::IsZoomed(hwnd))
            {
                // 最大化时窗口矩形比工作区四周各多出一圈缩放边框(那部分在屏幕外),
                // 原样当客户区用会把内容顶出屏幕一截, 所以按边框厚度缩回来。
                const Frame f = QueryFrame();
                nc->rgrc[0].left   += f.cx;
                nc->rgrc[0].top    += f.cy;
                nc->rgrc[0].right  -= f.cx;
                nc->rgrc[0].bottom -= f.cy;
            }
            // 只按 Win11 处理: Win11 的窗口矩形就是可见矩形, 客户区铺满即可。
            // 要兼容 Win10 的话, 非最大化时还得把 left/right/bottom 各内缩一个 Frame
            // (Win10 那圈是透明的不可见边框), 否则内容会溢出到可见边缘之外。
        }
        *out = 0; // 客户区 = 整个窗口矩形
        return true;

    case WM_NCHITTEST:
    {
        const LONG sx = GET_X_LPARAM(lParam);
        const LONG sy = GET_Y_LPARAM(lParam);

        // 缩放边框先判: 客户区铺满整个窗口后, 默认命中测试只会给 HTCLIENT, 原来属于非客户区
        // 的那一圈就失去了缩放能力, 这里按窗口矩形还回去。放在标题栏之前是为了留住上边缘,
        // 否则整条标题栏会吞掉顶部那一圈, 往上拖就再也缩不了尺寸。
        if (!::IsZoomed(hwnd))
        {
            RECT wr;
            if (::GetWindowRect(hwnd, &wr))
            {
                const Frame f = QueryFrame();
                const bool left   = sx < wr.left + f.cx;
                const bool right  = sx >= wr.right - f.cx;
                const bool top    = sy < wr.top + f.cy;
                const bool bottom = sy >= wr.bottom - f.cy;
                if (top && left)          { *out = HTTOPLEFT;     return true; }
                if (top && right)         { *out = HTTOPRIGHT;    return true; }
                if (bottom && left)       { *out = HTBOTTOMLEFT;  return true; }
                if (bottom && right)      { *out = HTBOTTOMRIGHT; return true; }
                if (left)                 { *out = HTLEFT;        return true; }
                if (right)                { *out = HTRIGHT;       return true; }
                if (top)                  { *out = HTTOP;         return true; }
                if (bottom)               { *out = HTBOTTOM;      return true; }
            }
        }

        TitleBarHits hits;
        if (TitleBarGetHits(&hits))
        {
            // 命中矩形在 ImGui 坐标系里, 而该坐标系原点未必就是屏幕原点: 未启用多视口时
            // 后端把主视口留在客户区左上角 (0,0)。先算出客户区原点的屏幕位置, 再把
            // 屏幕点平移进视口坐标系, 两种约定下都成立。
            RECT cr;
            if (::GetClientRect(hwnd, &cr))
            {
                POINT org = { cr.left, cr.top };
                ::ClientToScreen(hwnd, &org);
                const ImGuiViewport* vp = ImGui::GetMainViewport();
                const LONG x = (LONG)(sx - org.x + vp->Pos.x);
                const LONG y = (LONG)(sy - org.y + vp->Pos.y);

                // 三个按钮要让给 ImGui(它们要自己响应点击), 其余整条都是可拖动/可吸附的标题栏
                if (PtIn(hits.bar_min, hits.bar_max, x, y))
                {
                    const bool on_button =
                        PtIn(hits.min_min, hits.min_max, x, y) ||
                        PtIn(hits.max_min, hits.max_max, x, y) ||
                        PtIn(hits.close_min, hits.close_max, x, y);
                    *out = on_button ? (LRESULT)HTCLIENT : (LRESULT)HTCAPTION;
                    return true;
                }
            }
        }

        return false; // 客户区其余部分交回默认处理
    }

    case WM_SIZE:
    case WM_WINDOWPOSCHANGED:
        TitleBarSetMaximized(::IsZoomed(hwnd) != 0);
        return false; // 调用方还要用 WM_SIZE 重建交换链

    default:
        break;
    }
    return false;
}

} // namespace Fluent

#endif // _WIN32
