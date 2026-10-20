// im_fluent_demo - WinUI 3 风格控件库演示 (Win32 + DirectX11)
//
// 本文件为 UTF-8 编码。用 MSVC 编译请加 /utf-8(见 build_msvc.bat)。
//
// 编译(在 "x64 Native Tools Command Prompt for VS" 中，于本目录运行):
//   build_msvc.bat
//
// 命令行(全部 --名字=值, 供 tools/*.ps1 做视觉回归; 详见 docs/zh-CN/demo.md):
//   --page=N          启动时停在哪个导航页(0 主页 / 1 组件 / 2 输入 / 3 视图 / 4 设置 / 5 通知与设置)
//   --theme=dark|light 主题
//   --size=WxH        窗口外框像素尺寸(物理像素)
//   --pos=X,Y         窗口左上角屏幕坐标
//   --exit-after=SEC  跑够秒数自己退出(给脚本兜底, 不留孤儿进程)
//   --no-ini          不写 imgui.ini(截图基线可复现)
//   --hover=KEY       把鼠标注入到某个控件上(不动真实光标)
//   --click=KEY       在那个控件上合成一次按下/抬起
//   --frozen          停下演示程序自己推进的动画(自动进度条/图表相位), 让截图可复现
//   KEY 是下面 DemoMark() 登记过的稳定标识符, 与界面上的中文标签无关, 因此命令行是纯 ASCII。
//   --probe-list      打印所有可用 KEY 后退出

#include "imgui.h"
#include "imgui_impl_win32.h"
#include "imgui_impl_dx11.h"
#include "im_fluent.h"
#include "platform/win32_title_bar.h"
#include <d3d11.h>
#include <tchar.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#pragma comment(lib, "d3d11.lib")

// ---- 数据 ----
static ID3D11Device*           g_pd3dDevice = nullptr;
static ID3D11DeviceContext*    g_pd3dDeviceContext = nullptr;
static IDXGISwapChain*         g_pSwapChain = nullptr;
static UINT                    g_ResizeWidth = 0, g_ResizeHeight = 0;
static ID3D11RenderTargetView* g_mainRenderTargetView = nullptr;
static HWND                    g_main_hwnd = nullptr;   // 标题栏三个按钮要操作宿主窗口

static bool g_dark_theme = true;

// ---- 脚本化运行的参数 ----
struct DemoOptions {
    int         page       = -1;      // -1 = 保持默认(主页)
    bool        has_page   = false;
    bool        has_theme  = false;
    bool        dark       = true;
    int         w = 0, h = 0;         // 0 = 用默认尺寸
    int         x = -1, y = -1;       // -1 = 用默认位置
    float       exit_after = 0.0f;    // 秒, 0 = 不自动退
    bool        no_ini     = false;
    bool        frozen     = false;   // 演示程序自己推进的动画停在固定相位
    const char* hover      = nullptr;
    const char* click      = nullptr;
    bool        probe_list = false;
};
static DemoOptions g_opt;

// 目标控件的矩形登记表。DrawFluentDemo 每帧重画时把想暴露的控件标上 KEY,
// 主循环再把鼠标事件注入到它的中心 —— 合成的鼠标事件只进 ImGui 的事件队列,
// 不动系统光标, 因此不会误点到用户别的窗口上。
struct DemoProbe {
    const char* want  = nullptr;   // 要定位的 KEY
    ImVec2      min, max;
    bool        found = false;
    int         frames = 0;        // 找到之后又跑了多少帧
};
static DemoProbe g_probe;
static int  g_probe_rc = 0;        // 非 0 说明脚本要求的控件没找到
static bool g_probe_logged = false;
static bool g_probe_pressed = false;

// KEY -> 界面上的中文标签, 只给 --probe-list 用
struct DemoProbeKey { const char* key; const char* label; };
static const DemoProbeKey kProbeKeys[] = {
    { "nav-components",    "导航: 组件" },
    { "nav-views",         "导航: 视图" },
    { "nav-notifications", "导航: 通知与设置" },
    { "nav-settings",      "导航: 设置" },
    { "switch-dark",       "外观: 深色模式开关" },
    { "combo-theme",       "外观: 应用主题下拉" },
    { "btn-standard",      "按钮: 标准按钮" },
    { "btn-accent",        "按钮: 强调按钮" },
    { "check-auto-update", "选择: 开机自动启动" },
    { "toast-normal",      "通知: 普通按钮" },
    { "toast-error",       "通知: 错误按钮" },
    { "dialog-open",       "对话框: 是 / 否 / 取消" },
    { "settings-save",     "设置: 保存外观页的当前值" },
};

static void DemoMark(const char* key)
{
    if (g_probe.want == nullptr || strcmp(g_probe.want, key) != 0)
        return;
    // 每帧都重新量: 卡片入场动画会把版面往下推上百像素, 只在第一帧记一次的话
    // 注入的点击会落到空白处(实测点不到复选框/通知/对话框按钮)。
    g_probe.min = ImGui::GetItemRectMin();
    g_probe.max = ImGui::GetItemRectMax();
    if (g_probe.found)
        return;
    g_probe.found = true;
    // 打一行现场: 脚本据此确认"要点的控件真的在当前页面上"(此刻的矩形, 后面还会随版面移动)
    printf("probe: '%s' rect=(%.0f,%.0f %.0fx%.0f)\n", key, g_probe.min.x, g_probe.min.y,
           g_probe.max.x - g_probe.min.x, g_probe.max.y - g_probe.min.y);
    fflush(stdout);
}

// 把 "--name=value" 拆出 value; 不是这个 name 就返回 nullptr
static const char* OptValue(const char* arg, const char* name)
{
    const size_t n = strlen(name);
    if (strncmp(arg, name, n) != 0 || arg[n] != '=')
        return nullptr;
    return arg + n + 1;
}

static bool ParseArgs(int argc, char** argv)
{
    for (int i = 1; i < argc; i++)
    {
        const char* a = argv[i];
        const char* v;
        if ((v = OptValue(a, "--page")) != nullptr)         { g_opt.page = atoi(v); g_opt.has_page = true; }
        else if ((v = OptValue(a, "--theme")) != nullptr)   { g_opt.has_theme = true; g_opt.dark = strcmp(v, "light") != 0; }
        else if ((v = OptValue(a, "--size")) != nullptr)    { sscanf(v, "%dx%d", &g_opt.w, &g_opt.h); }
        else if ((v = OptValue(a, "--pos")) != nullptr)     { sscanf(v, "%d,%d", &g_opt.x, &g_opt.y); }
        else if ((v = OptValue(a, "--exit-after")) != nullptr) { g_opt.exit_after = (float)atof(v); }
        else if ((v = OptValue(a, "--hover")) != nullptr)   { g_opt.hover = v; }
        else if ((v = OptValue(a, "--click")) != nullptr)   { g_opt.click = v; }
        else if (strcmp(a, "--no-ini") == 0)                { g_opt.no_ini = true; }
        else if (strcmp(a, "--frozen") == 0)                { g_opt.frozen = true; }
        else if (strcmp(a, "--probe-list") == 0)            { g_opt.probe_list = true; }
        else { fprintf(stderr, "未知参数: %s\n", a); return false; }
    }
    if (g_opt.hover && g_opt.click && strcmp(g_opt.hover, g_opt.click) != 0)
    {
        fprintf(stderr, "--hover 和 --click 只能指向同一个控件\n");
        return false;
    }
    return true;
}

static void PrintProbeList()
{
    for (const DemoProbeKey& k : kProbeKeys)
        printf("%-18s %s\n", k.key, k.label);
}

// ---- 前置声明 ----
static bool CreateDeviceD3D(HWND hWnd);
static void CleanupDeviceD3D();
static void CreateRenderTarget();
static void CleanupRenderTarget();
static void DrawFluentDemo();
LRESULT WINAPI WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

int main(int argc, char** argv)
{
    if (!ParseArgs(argc, argv))
        return 2;
    if (g_opt.probe_list)
    {
        PrintProbeList();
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
        g_dark_theme = g_opt.dark;
    ImGui::StyleColorsDark();
    Fluent::ApplyTheme(g_dark_theme);           // 先装主题(定下样式)
    ImGuiStyle& style = ImGui::GetStyle();
    style.ScaleAllSizes(main_scale);            // 非字体度量按 DPI 缩放(1.93 字体由 FontScaleDpi 负责)
    style.FontScaleDpi = main_scale;
    io.ConfigDpiScaleFonts = true;
    Fluent::LoadFonts(16.0f, true);             // Segoe UI + 微软雅黑合并 + 图标字体

    ImGui_ImplWin32_Init(hwnd);
    ImGui_ImplDX11_Init(g_pd3dDevice, g_pd3dDeviceContext);

    g_probe.want = g_opt.click ? g_opt.click : g_opt.hover;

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
        // 用的是上一帧量到的矩形, 版面静止时两帧之间没有差别。
        if (g_probe.want != nullptr && g_probe.found)
        {
            io.ConfigInputTrickleEventQueue = false; // 让按下/抬起在同一帧内按序生效
            io.AddMousePosEvent((g_probe.min.x + g_probe.max.x) * 0.5f,
                                (g_probe.min.y + g_probe.max.y) * 0.5f);
            if (g_opt.click)
            {
                // 先悬停几帧(让 hover 动画走完), 再按下、保持、抬起
                const int f = g_probe.frames;
                if (f >= 8 && f < 12)
                {
                    io.AddMouseButtonEvent(0, true);
                    if (!g_probe_pressed)
                    {
                        g_probe_pressed = true;
                        printf("probe: 已注入按下 (%.0f,%.0f)\n",
                               (g_probe.min.x + g_probe.max.x) * 0.5f,
                               (g_probe.min.y + g_probe.max.y) * 0.5f);
                        fflush(stdout);
                    }
                }
                else if (f >= 12)
                    io.AddMouseButtonEvent(0, false);
            }
            g_probe.frames++;
        }

        ImGui::NewFrame();

        DrawFluentDemo();

        if (g_probe.want != nullptr && !g_probe.found && ImGui::GetFrameCount() > 30)
        {
            if (!g_probe_logged)
            {
                g_probe_logged = true;
                g_probe_rc = 3;
                fprintf(stderr, "probe: 控件 '%s' 在当前页面上不存在(30 帧内没被标记到)\n", g_probe.want);
                fflush(stderr);
            }
            done = true; // 再等下去也没有意义
        }

        ImGui::Render();
        const float v = g_dark_theme ? 0.075f : 0.88f;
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
    return g_probe_rc;
}

// ------------------------------------------------------------ 演示 UI ----

static const char* DialogResultName(Fluent::DialogResult r)
{
    switch (r)
    {
    case Fluent::DialogResult::Primary:   return "主按钮(确定/是)";
    case Fluent::DialogResult::Secondary: return "次按钮(否)";
    case Fluent::DialogResult::Close:     return "取消 / Esc";
    default:                              return "还没有点过";
    }
}

static void DrawFluentDemo()
{
    static bool   s_check_auto_update = true, s_check_analytics = false;
    static bool   s_switch_notify = true, s_switch_anim = false;
    static bool   s_togglebtn = false;
    static int    s_radio = 1;
    static int    s_combo_theme = 0;
    static int    s_volume = 62;
    static float  s_opacity = 75.0f;
    static float  s_progress = 0.0f;
    static int    s_clicks = 0;
    static char   s_name[64] = "张三";
    static char   s_desc[256] = "在 WinUI 3 风格控件库里输入多行文本。";
    static int    s_progress_dir = 1;

    // 新增控件演示状态
    static float  s_nb_zoom = 1.0f;
    static int    s_nb_count = 3;
    static float  s_drag_x = 12.5f;
    static int    s_drag_n = 40;
    static float  s_accent_col[3] = { 0x00 / 255.0f, 0x78 / 255.0f, 0xD4 / 255.0f };
    static float  s_tint_col[4] = { 0.10f, 0.70f, 0.35f, 1.0f };
    static int    s_list_sel = 1;
    static int    s_tab = 0;
    static bool   s_menu_new = false;
    static float  s_plot[64];
    static int    s_nav_page = 0;   // 左侧导航栏当前页

    // 通知 / 对话框 / 持久化演示状态
    static char             s_rename[64] = "readme.md";
    static char             s_cfg_path[512] = "";
    static Fluent::DialogResult s_last_result = Fluent::DialogResult::None;
    if (!s_cfg_path[0])
        Fluent::Settings::DefaultPath(s_cfg_path, IM_COUNTOF(s_cfg_path), "im_fluent_demo");

    if (!g_opt.frozen)
    {
        s_progress += 0.006f * s_progress_dir;
        if (s_progress >= 1.0f) s_progress_dir = -1;
        if (s_progress <= 0.0f) s_progress_dir = 1;
    }
    else
    {
        s_progress = 0.42f;
    }

    static const char* kThemeItems[] = { "跟随系统", "浅色", "深色" };

    // ---------------- 自绘标题栏(贴客户区顶部, 独立于内容窗口) ----------------
    Fluent::TitleBarConfig tb_cfg;
    tb_cfg.title = "WinUI 3 控件库演示";
    tb_cfg.icon  = Fluent::Icon::Home;
    Fluent::TitleBarEvents tb_ev;
    Fluent::TitleBar(tb_cfg, &tb_ev);
    if (tb_ev.minimize)
        ::ShowWindow(g_main_hwnd, SW_MINIMIZE);
    if (tb_ev.toggle_maximize)
        ::ShowWindow(g_main_hwnd, Fluent::TitleBarIsMaximized() ? SW_RESTORE : SW_MAXIMIZE);
    if (tb_ev.close)
        ::DestroyWindow(g_main_hwnd);

    // ---------------- 内容主窗口: 铺满标题栏以下的整个客户区 ----------------
    const ImGuiViewport* vp = ImGui::GetMainViewport();
    const float tb_h = Fluent::TitleBarHeight();
    const float body_h = vp->Size.y > tb_h ? vp->Size.y - tb_h : 0.0f;
    ImGui::SetNextWindowPos(ImVec2(vp->Pos.x, vp->Pos.y + tb_h), ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(vp->Size.x, body_h), ImGuiCond_Always);
    // 主窗口内边距置 0, 导航栏才能贴住窗口左边缘并占满整个高度
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
    ImGui::Begin("WinUI 3 控件库 ## fluent_demo", nullptr,
        ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus);
    ImGui::PopStyleVar(); // 内边距已在 Begin 时快照

    // ---------------- 左侧导航栏 (NavigationView) ----------------
    if (g_opt.has_page)
        s_nav_page = g_opt.page;   // 脚本模式下钉死在某页, 保证同一命令同一画面
    Fluent::BeginNavigationView("fluent_nav", 200.0f);
    Fluent::NavPaneTitle("WinUI 3 演示");
    if (Fluent::NavItem("主页", Fluent::Icon::Home, s_nav_page == 0)) s_nav_page = 0;
    if (Fluent::NavItem("组件", 0xE734, s_nav_page == 1)) s_nav_page = 1;
    DemoMark("nav-components");
    if (Fluent::NavItem("输入", 0xE765, s_nav_page == 2)) s_nav_page = 2;
    if (Fluent::NavItem("视图", 0xE890, s_nav_page == 3)) s_nav_page = 3;
    DemoMark("nav-views");
    if (Fluent::NavItem("通知与设置", Fluent::Icon::Info, s_nav_page == 5)) s_nav_page = 5;
    DemoMark("nav-notifications");
    Fluent::NavPaneFooter(1);
    if (Fluent::NavItem("设置", Fluent::Icon::Settings, s_nav_page == 4)) s_nav_page = 4;
    DemoMark("nav-settings");
    Fluent::EndNavigationView();

    // ---------------- 右侧内容列: 顶部菜单栏 + 可滚动内容 ----------------
    ImGui::SameLine(0, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(16.0f, 10.0f));
    // 子窗口默认会强制清零 WindowPadding, 必须显式加 AlwaysUseWindowPadding 才生效
    ImGui::BeginChild("fluent_content", ImVec2(0.0f, 0.0f), ImGuiChildFlags_AlwaysUseWindowPadding, ImGuiWindowFlags_MenuBar);
    if (Fluent::BeginMenuBar())
    {
        if (Fluent::BeginMenu("文件"))
        {
            Fluent::MenuItem("新建", "Ctrl+N", &s_menu_new);
            Fluent::MenuItem("打开…", "Ctrl+O");
            Fluent::MenuItem("保存", "Ctrl+S");
            Fluent::EndMenu();
        }
        if (Fluent::BeginMenu("视图"))
        {
            if (Fluent::MenuItem("深色模式", NULL, g_dark_theme))
            {
                g_dark_theme = !g_dark_theme;
                Fluent::ApplyTheme(g_dark_theme);
            }
            Fluent::EndMenu();
        }
        Fluent::EndMenuBar();
    }

    Fluent::TextTitle("Fluent Design 演示");
    Fluent::TextCaption("Dear ImGui 之上的 WinUI 3 风格基础控件");
    ImGui::Spacing();

    // ================================ 外观 ================================
    if (s_nav_page == 0 || s_nav_page == 4)
    {
        if (Fluent::BeginCard("card_appearance"))
        {
            Fluent::TextSubtitle("外观");
            if (Fluent::ToggleSwitch("深色模式", &g_dark_theme, "开", "关"))
                Fluent::ApplyTheme(g_dark_theme);
            DemoMark("switch-dark");
            Fluent::SliderInt("音量", &s_volume, 0, 100, "%d%%");
            Fluent::SliderFloat("不透明度", &s_opacity, 0.0f, 100.0f, "%.0f%%");
            const bool theme_open = Fluent::BeginCombo("应用主题", kThemeItems[s_combo_theme]);
            DemoMark("combo-theme");
            if (theme_open)
            {
                for (int i = 0; i < 3; i++)
                {
                    bool is_sel = (s_combo_theme == i);
                    if (ImGui::Selectable(kThemeItems[i], is_sel))
                        s_combo_theme = i;
                }
                Fluent::EndCombo();
            }
        }
        Fluent::EndCard();
    }


    // ================================ 按钮 ================================
    if (s_nav_page == 1)
    {
        if (Fluent::BeginCard("card_buttons"))
        {
            Fluent::TextSubtitle("按钮");
            ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(8.0f, 8.0f));
            if (Fluent::Button("标准按钮")) s_clicks++;
            DemoMark("btn-standard");
            ImGui::SameLine();
            if (Fluent::AccentButton("强调按钮")) s_clicks++;
            DemoMark("btn-accent");
            ImGui::SameLine();
            if (Fluent::SubtleButton("次要按钮")) s_clicks++;
            ImGui::SameLine();
            if (Fluent::HyperlinkButton("超链接")) s_clicks++;
            ImGui::SameLine();
            if (Fluent::IconButton(Fluent::Icon::Settings, "设置")) s_clicks++;
            ImGui::SameLine();
            if (Fluent::IconButton(Fluent::Icon::Search, "搜索")) s_clicks++;
            ImGui::PopStyleVar();

            if (Fluent::ToggleButton("锁定", &s_togglebtn, "已锁定"))
                s_clicks++;
            ImGui::SameLine();
            Fluent::Badge("NEW", ImVec4(0.04f, 0.60f, 0.24f, 1.0f));
            ImGui::SameLine();
            Fluent::TextCaption("点击次数: %d", s_clicks);
        }
        Fluent::EndCard();
    }


    // ================================ 选择 ================================
    if (s_nav_page == 1 || s_nav_page == 4)
    {
        if (Fluent::BeginCard("card_selection"))
        {
            Fluent::TextSubtitle("选择控件");
            Fluent::CheckBox("开机自动启动", &s_check_auto_update);
            DemoMark("check-auto-update");
            Fluent::CheckBox("发送匿名使用数据", &s_check_analytics);
            ImGui::Spacing();
            Fluent::RadioButton("紧凑", &s_radio, 0);
            Fluent::RadioButton("默认", &s_radio, 1);
            Fluent::RadioButton("宽松", &s_radio, 2);
            ImGui::Spacing();
            Fluent::ToggleSwitch("显示通知", &s_switch_notify);
            Fluent::ToggleSwitch("动画效果", &s_switch_anim);
        }
        Fluent::EndCard();
    }


    // ================================ 进度 ================================
    if (s_nav_page == 1)
    {
        if (Fluent::BeginCard("card_progress"))
        {
            Fluent::TextSubtitle("进度");
            Fluent::ProgressBar(s_progress, ImVec2(-1.0f, 0.0f), "下载中…");
            ImGui::Spacing();
            ImGui::Columns(2, nullptr, false);
            Fluent::ProgressRing(36.0f);
            ImGui::SameLine();
            Fluent::TextCaption("ProgressRing 不确定进度");
            ImGui::NextColumn();
            Fluent::TextBody("侧边原生控件也被主题覆盖:");
            ImGui::Checkbox("原生复选框", &s_check_analytics);
            ImGui::Columns(1);
        }
        Fluent::EndCard();
    }


    // ================================ 输入 ================================
    if (s_nav_page == 2)
    {
        if (Fluent::BeginCard("card_input"))
        {
            Fluent::TextSubtitle("输入");
            Fluent::InputText("昵称", s_name, IM_COUNTOF(s_name));
            Fluent::InputTextMultiline("备注", s_desc, IM_COUNTOF(s_desc), ImVec2(-1.0f, 0.0f));
            if (ImGui::IsItemHovered())
                Fluent::Tooltip("悬停 1 秒后可编辑多行文本");
        }
        Fluent::EndCard();
    }


    // ================================ 数值 ================================
    if (s_nav_page == 2)
    {
        if (Fluent::BeginCard("card_number"))
        {
            Fluent::TextSubtitle("数值输入 / NumberBox");
            Fluent::NumberFloat("缩放", &s_nb_zoom, 0.1f, 0.5f, 4.0f, "%.1f");
            Fluent::NumberInt("数量", &s_nb_count, 1, 0, 99);
            Fluent::DragFloat("偏移", &s_drag_x, 0.5f, -100.0f, 100.0f, "%.1f");
            Fluent::DragInt("强度", &s_drag_n, 1.0f, 0, 100, "%d");
            Fluent::InputFloat("精确值", &s_nb_zoom, 0.0f, 0.0f, "%.2f");
        }
        Fluent::EndCard();
    }


    // ================================ 颜色 ================================
    if (s_nav_page == 2)
    {
        if (Fluent::BeginCard("card_color"))
        {
            Fluent::TextSubtitle("颜色");
            Fluent::ColorEdit3("强调色", s_accent_col);
            Fluent::ColorEdit4("半透明色", s_tint_col);
            Fluent::ColorPicker3("取色器", s_accent_col);
        }
        Fluent::EndCard();
    }


    // ================================ 列表 ================================
    if (s_nav_page == 3)
    {
        if (Fluent::BeginCard("card_list"))
        {
            Fluent::TextSubtitle("列表 / ListView");
            static const char* kNav[] = { "主页", "收件箱", "日历", "联系人", "设置" };
            if (Fluent::BeginListBox("导航", ImVec2(-1.0f, 0.0f)))
            {
                for (int i = 0; i < IM_COUNTOF(kNav); i++)
                    if (Fluent::Selectable(kNav[i], s_list_sel == i))
                        s_list_sel = i;
                Fluent::EndListBox();
            }
            Fluent::TextCaption("当前选中: %s", kNav[s_list_sel]);
        }
        Fluent::EndCard();
    }


    // ================================ 树 ================================
    if (s_nav_page == 3)
    {
        if (Fluent::BeginCard("card_tree"))
        {
            Fluent::TextSubtitle("树形 / Expander");
            if (Fluent::TreeNodeEx("文档", true))
            {
                if (Fluent::TreeNode("图片"))
                {
                    Fluent::TextBody("logo.png");
                    Fluent::TextBody("banner.jpg");
                    Fluent::TreePop();
                }
                Fluent::TextBody("readme.md");
                Fluent::TreePop();
            }
            if (Fluent::CollapsingHeader("高级设置", true))
                Fluent::CheckBox("启用实验性功能", &s_check_analytics);
        }
        Fluent::EndCard();
    }


    // ================================ 选项卡 ================================
    if (s_nav_page == 3)
    {
        if (Fluent::BeginCard("card_tabs"))
        {
            Fluent::TextSubtitle("选项卡 / TabView");
            if (Fluent::BeginTabBar("fluent_tabs"))
            {
                if (Fluent::BeginTabItem("常规")) { s_tab = 0; Fluent::TextBody("常规选项卡内容"); Fluent::EndTabItem(); }
                if (Fluent::BeginTabItem("安全")) { s_tab = 1; Fluent::TextBody("安全选项卡内容"); Fluent::EndTabItem(); }
                if (Fluent::BeginTabItem("关于")) { s_tab = 2; Fluent::TextBody("关于选项卡内容"); Fluent::EndTabItem(); }
                Fluent::EndTabBar();
            }
            Fluent::TextCaption("活动选项卡索引: %d", s_tab);
        }
        Fluent::EndCard();
    }


    // ================================ 表格 ================================
    if (s_nav_page == 3)
    {
        if (Fluent::BeginCard("card_table"))
        {
            Fluent::TextSubtitle("表格 / DataGrid");
            if (Fluent::BeginTable("fluent_tbl", 3, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg, ImVec2(-1.0f, 0.0f)))
            {
                ImGui::TableSetupColumn("名称");
                ImGui::TableSetupColumn("状态");
                ImGui::TableSetupColumn("大小");
                ImGui::TableHeadersRow();
                for (int i = 0; i < 4; i++)
                {
                    ImGui::TableNextRow();
                    ImGui::TableSetColumnIndex(0); ImGui::Text("文件 %d", i + 1);
                    ImGui::TableSetColumnIndex(1); ImGui::Text("%s", (i % 2) ? "同步" : "本地");
                    ImGui::TableSetColumnIndex(2); ImGui::Text("%.1f KB", (i + 1) * 12.5f);
                }
                Fluent::EndTable();
            }
        }
        Fluent::EndCard();
    }


    // ================================ 图表 ================================
    if (s_nav_page == 3)
    {
        if (Fluent::BeginCard("card_plot"))
        {
            Fluent::TextSubtitle("图表 / Plot");
            const float t = g_opt.frozen ? 0.0f : (float)ImGui::GetTime();
            for (int i = 0; i < IM_COUNTOF(s_plot); i++)
                s_plot[i] = sinf(i * 0.35f + t) * 0.5f + 0.5f;
            Fluent::PlotLines("波形", s_plot, IM_COUNTOF(s_plot));
            Fluent::PlotHistogram("直方图", s_plot, IM_COUNTOF(s_plot));
        }
        Fluent::EndCard();
    }


    // ================================ 通知 / 对话框 / 设置持久化 ================================
    if (s_nav_page == 5)
    {
        if (Fluent::BeginCard("card_toast"))
        {
            Fluent::TextSubtitle("Toast 通知");
            ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(8.0f, 8.0f));
            if (Fluent::Button("普通"))
                Fluent::ShowToast("已保存", "配置文件已经写入磁盘。");
            DemoMark("toast-normal");
            ImGui::SameLine();
            if (Fluent::Button("成功"))
                Fluent::ShowToast("编译完成", "全部 42 个目标都是最新的。", Fluent::ToastVariant::Success);
            ImGui::SameLine();
            if (Fluent::Button("警告"))
                Fluent::ShowToast("磁盘空间不足", "剩余不足 1 GB, 建议先清理。", Fluent::ToastVariant::Warning);
            ImGui::SameLine();
            if (Fluent::Button("错误"))
                Fluent::ShowToast("连接失败", "无法访问设备 /dev/ttyACM0。", Fluent::ToastVariant::Error);
            DemoMark("toast-error");
            ImGui::PopStyleVar();
            ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(8.0f, 8.0f));
            if (Fluent::Button("长文本"))
                Fluent::ShowToast("这是一条会被折行的长通知",
                    "Toast 的正文按卡片宽度自动断行, 中文没有空格也能在任意字符处折断, "
                    "因此不会把卡片撑破或者把字裁掉。", Fluent::ToastVariant::Info, 8.0f);
            ImGui::SameLine();
            if (Fluent::Button("常驻(不自动关)"))
                Fluent::ShowToast("等待操作", "鼠标悬停会暂停计时, 点卡片或右上角叉关闭。",
                                  Fluent::ToastVariant::Info, -1.0f);
            ImGui::SameLine();
            if (Fluent::Button("关闭全部"))
                Fluent::Toasts().Dismiss(0);
            ImGui::PopStyleVar();
            Fluent::TextCaption("队列中(含淡出): %d 条", Fluent::Toasts().Count());
        }
        Fluent::EndCard();

        if (Fluent::BeginCard("card_dialog"))
        {
            Fluent::TextSubtitle("ContentDialog 模态对话框");
            ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(8.0f, 8.0f));
            if (Fluent::Button("是 / 否 / 取消"))
                Fluent::OpenDialog("del");
            DemoMark("dialog-open");
            ImGui::SameLine();
            if (Fluent::Button("一步式消息框"))
                Fluent::OpenDialog("tip");
            ImGui::SameLine();
            if (Fluent::Button("带输入框"))
                Fluent::OpenDialog("ask");
            ImGui::PopStyleVar();
            Fluent::TextCaption("最后一次结果: %s", DialogResultName(s_last_result));
        }
        Fluent::EndCard();

        if (Fluent::BeginCard("card_settings"))
        {
            Fluent::TextSubtitle("设置持久化(JSON)");
            Fluent::TextCaption("%s", s_cfg_path);
            ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(8.0f, 8.0f));
            const bool save_clicked = Fluent::Button("保存外观页的当前值");
            DemoMark("settings-save");
            if (save_clicked)
            {
                Fluent::Settings s;
                s.SetBool("theme.dark", g_dark_theme);
                s.SetInt("appearance.volume", s_volume);
                s.SetFloat("appearance.opacity", s_opacity);
                s.SetString("profile.name", s_name);
                const bool ok = s.Save(s_cfg_path);
                Fluent::ShowToast(ok ? "已保存" : "保存失败", s_cfg_path,
                                  ok ? Fluent::ToastVariant::Success : Fluent::ToastVariant::Error);
            }
            ImGui::SameLine();
            if (Fluent::Button("重新载入"))
            {
                Fluent::Settings s;
                if (s.Load(s_cfg_path))
                {
                    const bool dark = s.GetBool("theme.dark", g_dark_theme);
                    if (dark != g_dark_theme)
                    {
                        g_dark_theme = dark;
                        Fluent::ApplyTheme(g_dark_theme);
                    }
                    s_volume  = (int)s.GetInt("appearance.volume", s_volume);
                    s_opacity = (float)s.GetFloat("appearance.opacity", s_opacity);
                    if (s.Has("profile.name"))
                    {
                        strncpy(s_name, s.GetString("profile.name"), IM_COUNTOF(s_name) - 1);
                        s_name[IM_COUNTOF(s_name) - 1] = '\0';
                    }
                    Fluent::ShowToast("已读取", "外观页的值已经换成文件里的内容。", Fluent::ToastVariant::Success);
                }
                else
                {
                    Fluent::ShowToast("读取失败", "还没有配置文件, 先点一次保存。", Fluent::ToastVariant::Warning);
                }
            }
            ImGui::PopStyleVar();
        }
        Fluent::EndCard();
    }


    ImGui::EndChild();
    ImGui::PopStyleVar();

    // ---- 模态对话框: 固定在主窗口作用域里绘制, 与当前停在哪个导航页无关 ----
    Fluent::DialogResult res = Fluent::DialogResult::None;
    if (Fluent::BeginDialog("del", "删除文件"))
    {
        Fluent::TextBody("确定要删除选中的 3 个文件吗?此操作不可撤销。");
        Fluent::DialogFooter(Fluent::DialogButtons::YesNoCancel);
    }
    res = Fluent::EndDialog();

    {
        Fluent::DialogResult r2 = Fluent::DialogResult::None;
        Fluent::MessageDialog("tip", "提示",
            "MessageDialog 适合只有一段说明文字加标准按钮的场合, 不用自己配对 Begin/End。",
            Fluent::DialogButtons::Ok, &r2);
        if (r2 != Fluent::DialogResult::None) res = r2;
    }

    if (Fluent::BeginDialog("ask", "重命名"))
    {
        Fluent::InputText("新名称", s_rename, IM_COUNTOF(s_rename));
        Fluent::TextCaption("在输入框里按回车是换行/提交输入, 不会触发默认按钮。");
        Fluent::DialogFooter(Fluent::DialogButtons::OkCancel);
    }
    {
        Fluent::DialogResult r3 = Fluent::EndDialog();
        if (r3 != Fluent::DialogResult::None) res = r3;
    }
    if (res != Fluent::DialogResult::None)
        s_last_result = res;

    ImGui::End();

    // ---- Toast 画在所有窗口之后, 保证浮在最上层 ----
    Fluent::Toasts().Render(ImVec2(-16.0f, -16.0f));
}

// ---------------------------------------------------------- D3D 辅助 ----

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
