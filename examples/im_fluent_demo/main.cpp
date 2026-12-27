// im_fluent_demo - WinUI 3 风格控件库演示 (Win32 + DirectX11)
//
// 本文件只负责 Windows 后端: 命令行、Win32 窗口、D3D11 设备、Dear ImGui 初始化、主循环、探针注入。
// 非 Windows 平台的同一套演示走 main_sdl.cpp(SDL2 + OpenGL 3), 界面代码完全共用。
// 界面代码按职责分在:
//   demo_ui.cpp        标题栏 / 导航栏 / 内容列 / 页面分发 / 对话框 / Toast
//   demo_cards.cpp     跨页面复用的外观卡片与选择卡片
//   page_*.cpp         每个导航页一个文件
//   demo_probe.cpp     --hover/--click 的 KEY 登记与鼠标注入
//   demo_options.cpp   命令行解析
//
// 本文件为 UTF-8 编码。用 MSVC 编译请加 /utf-8(见 build_msvc.bat)。
//
// 命令行(全部 --名字=值, 供 tools/*.ps1 做视觉回归; 详见 docs/zh-CN/demo.md):
//   --page=N          启动时停在哪个导航页(0 主页 / 1 组件 / 2 输入 / 3 视图 / 4 设置 / 5 通知与设置 / 6 扩展 / 7 全部控件 / 8 新增控件)
//   --theme=dark|light 主题
//   --size=WxH        窗口外框像素尺寸(物理像素)
//   --pos=X,Y         窗口左上角屏幕坐标
//   --exit-after=SEC  跑够秒数自己退出(给脚本兜底, 不留孤儿进程)
//   --no-ini          不写 imgui.ini(截图基线可复现)
//   --hover=KEY       把鼠标注入到某个控件上(不动真实光标)
//   --click=KEY       在那个控件上合成一次按下/抬起
//   --frozen          停下演示程序自己推进的动画(自动进度条/图表相位), 让截图可复现
//   KEY 是 DemoMark() 登记过的稳定标识符, 与界面上的中文标签无关, 因此命令行是纯 ASCII。
//   --probe-list      打印所有可用 KEY 后退出

#include "demo.h"

#include "imgui_impl_win32.h"
#include "imgui_impl_dx11.h"
#include "platform/win32_title_bar.h"
#include <d3d11.h>
#include <stdio.h>

#pragma comment(lib, "d3d11.lib")

// ---------------------------------------------------------- D3D 状态 ----

static ID3D11Device*           g_pd3dDevice = nullptr;
static ID3D11DeviceContext*    g_pd3dDeviceContext = nullptr;
static IDXGISwapChain*         g_pSwapChain = nullptr;
static UINT                    g_ResizeWidth = 0, g_ResizeHeight = 0;
static ID3D11RenderTargetView* g_mainRenderTargetView = nullptr;
static HWND                    g_main_hwnd = nullptr;   // 标题栏三个按钮要操作宿主窗口

// ---- 标题栏按钮的动作: 界面代码不直接碰 HWND ----
void DemoWindowMinimize() { ::ShowWindow(g_main_hwnd, SW_MINIMIZE); }

void DemoWindowToggleMaximize()
{
    ::ShowWindow(g_main_hwnd, Fluent::TitleBarIsMaximized() ? SW_RESTORE : SW_MAXIMIZE);
}

void DemoWindowClose() { ::DestroyWindow(g_main_hwnd); }

// ---------------------------------------------------------- D3D 辅助 ----

static void CreateRenderTarget();
static void CleanupRenderTarget();

static bool CreateDeviceD3D(HWND hWnd)
{
    DXGI_SWAP_CHAIN_DESC sd;
    ZeroMemory(&sd, sizeof(sd));
    sd.BufferCount = 2;
    sd.BufferDesc.Width = 0;
    sd.BufferDesc.Height = 0;
    sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferDesc.RefreshRate.Numerator = 60;
    sd.BufferDesc.RefreshRate.Denominator = 1;
    sd.Flags = DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH;
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow = hWnd;
    sd.SampleDesc.Count = 1;
    sd.SampleDesc.Quality = 0;
    sd.Windowed = TRUE;
    sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

    UINT createDeviceFlags = 0;
    D3D_FEATURE_LEVEL featureLevel;
    const D3D_FEATURE_LEVEL featureLevelArray[2] = { D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_0, };
    HRESULT res = D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, createDeviceFlags, featureLevelArray, 2,
        D3D11_SDK_VERSION, &sd, &g_pSwapChain, &g_pd3dDevice, &featureLevel, &g_pd3dDeviceContext);
    if (res == DXGI_ERROR_UNSUPPORTED)
        res = D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, createDeviceFlags, featureLevelArray, 2,
            D3D11_SDK_VERSION, &sd, &g_pSwapChain, &g_pd3dDevice, &featureLevel, &g_pd3dDeviceContext);
    if (res != S_OK)
        return false;

    CreateRenderTarget();
    return true;
}

static void CleanupDeviceD3D()
{
    CleanupRenderTarget();
    if (g_pSwapChain) { g_pSwapChain->Release(); g_pSwapChain = nullptr; }
    if (g_pd3dDeviceContext) { g_pd3dDeviceContext->Release(); g_pd3dDeviceContext = nullptr; }
    if (g_pd3dDevice) { g_pd3dDevice->Release(); g_pd3dDevice = nullptr; }
}

static void CreateRenderTarget()
{
    ID3D11Texture2D* pBackBuffer;
    g_pSwapChain->GetBuffer(0, IID_PPV_ARGS(&pBackBuffer));
    g_pd3dDevice->CreateRenderTargetView(pBackBuffer, nullptr, &g_mainRenderTargetView);
    pBackBuffer->Release();
}

static void CleanupRenderTarget()
{
    if (g_mainRenderTargetView) { g_mainRenderTargetView->Release(); g_mainRenderTargetView = nullptr; }
}

// 由 imgui_impl_win32.cpp 提供
extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

LRESULT WINAPI WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    if (ImGui_ImplWin32_WndProcHandler(hWnd, msg, wParam, lParam))
        return true;

    // 自绘标题栏: 吃掉 WM_NCCALCSIZE / WM_NCHITTEST, 其余消息原样交回
    LRESULT tb_result = 0;
    if (Fluent::Win32TitleBarWndProc(hWnd, msg, wParam, lParam, &tb_result))
        return tb_result;

    switch (msg)
    {
    case WM_SIZE:
        if (wParam == SIZE_MINIMIZED)
            return 0;
        g_ResizeWidth = (UINT)LOWORD(lParam);
        g_ResizeHeight = (UINT)HIWORD(lParam);
        return 0;
    case WM_SYSCOMMAND:
        if ((wParam & 0xfff0) == SC_KEYMENU)
            return 0;
        break;
    case WM_DESTROY:
        ::PostQuitMessage(0);
        return 0;
    }
    return ::DefWindowProcW(hWnd, msg, wParam, lParam);
}

// ---------------------------------------------------------- 入口 ----

int main(int argc, char** argv)
{
    if (!DemoParseArgs(argc, argv))
        return 2;
    if (g_opt.probe_list)
    {
        ProbePrintList();
        return 0;
    }

    ImGui_ImplWin32_EnableDpiAwareness();
    float main_scale = ImGui_ImplWin32_GetDpiScaleForMonitor(::MonitorFromPoint(POINT{ 0, 0 }, MONITOR_DEFAULTTOPRIMARY));

    WNDCLASSEXW wc = { sizeof(wc), CS_CLASSDC, WndProc, 0L, 0L, GetModuleHandle(nullptr), nullptr, nullptr, nullptr, nullptr, L"Fluent Demo", nullptr };
    ::RegisterClassExW(&wc);
    const int win_w = g_opt.w > 0 ? g_opt.w : (int)(980 * main_scale);
    const int win_h = g_opt.h > 0 ? g_opt.h : (int)(720 * main_scale);
    const int win_x = g_opt.x >= 0 ? g_opt.x : 100;
    const int win_y = g_opt.y >= 0 ? g_opt.y : 100;
    HWND hwnd = ::CreateWindowW(wc.lpszClassName, L"Dear ImGui - WinUI 3 控件库演示", WS_OVERLAPPEDWINDOW, win_x, win_y,
        win_w, win_h, nullptr, nullptr, wc.hInstance, nullptr);
    g_main_hwnd = hwnd;
    Fluent::Win32TitleBarInstall(hwnd); // 去掉系统标题栏, 改由 Fluent::TitleBar 自绘

    if (!CreateDeviceD3D(hwnd))
    {
        CleanupDeviceD3D();
        ::UnregisterClassW(wc.lpszClassName, wc.hInstance);
        return 1;
    }

    ::ShowWindow(hwnd, SW_SHOWDEFAULT);
    ::UpdateWindow(hwnd);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
    if (g_opt.no_ini)
        io.IniFilename = nullptr;

    if (g_opt.has_theme)
        g_demo.dark_theme = g_opt.dark;
    ImGui::StyleColorsDark();
    Fluent::ApplyTheme(g_demo.dark_theme);      // 先装主题(定下样式)
    ImGuiStyle& style = ImGui::GetStyle();
    style.ScaleAllSizes(main_scale);            // 非字体度量按 DPI 缩放(1.93 字体由 FontScaleDpi 负责)
    style.FontScaleDpi = main_scale;
    io.ConfigDpiScaleFonts = true;
    Fluent::LoadFonts(16.0f, true);             // Segoe UI + 微软雅黑合并 + 图标字体

    ImGui_ImplWin32_Init(hwnd);
    ImGui_ImplDX11_Init(g_pd3dDevice, g_pd3dDeviceContext);

    ProbeSetTarget(g_opt.click ? g_opt.click : g_opt.hover);

    bool done = false;
    while (!done)
    {
        MSG msg;
        while (::PeekMessage(&msg, nullptr, 0U, 0U, PM_REMOVE))
        {
            ::TranslateMessage(&msg);
            ::DispatchMessage(&msg);
            if (msg.message == WM_QUIT)
                done = true;
        }
        if (done)
            break;

        if (g_ResizeWidth != 0 && g_ResizeHeight != 0)
        {
            CleanupRenderTarget();
            g_pSwapChain->ResizeBuffers(0, g_ResizeWidth, g_ResizeHeight, DXGI_FORMAT_UNKNOWN, 0);
            g_ResizeWidth = g_ResizeHeight = 0;
            CreateRenderTarget();
        }

        ImGui_ImplDX11_NewFrame();
        ImGui_ImplWin32_NewFrame();

        // 合成鼠标: 事件只写进 ImGui 的队列, 真实光标一动不动。
        ProbeInject(io);

        ImGui::NewFrame();

        DrawFluentDemo();

        if (ProbeFailed())
            done = true; // 再等下去也没有意义

        ImGui::Render();
        const float v = g_demo.dark_theme ? 0.075f : 0.88f;
        const float bg[4] = { v, v, v, 1.0f };
        g_pd3dDeviceContext->OMSetRenderTargets(1, &g_mainRenderTargetView, nullptr);
        g_pd3dDeviceContext->ClearRenderTargetView(g_mainRenderTargetView, bg);
        ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());

        g_pSwapChain->Present(1, 0);

        if (g_opt.exit_after > 0.0f && ImGui::GetTime() >= g_opt.exit_after)
            done = true;
    }

    ImGui_ImplDX11_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();

    CleanupDeviceD3D();
    ::DestroyWindow(hwnd);
    ::UnregisterClassW(wc.lpszClassName, wc.hInstance);
    return ProbeExitCode();
}
