// im_fluent_demo - WinUI 3 风格控件库演示 (Linux / macOS: SDL2 + OpenGL 3)
//
// Windows 上的后端是 main.cpp (Win32 + DirectX 11); 本文件只在非 Windows 平台参与编译
// (见 examples/im_fluent_demo/CMakeLists.txt)。两边共用 demo.h / demo_ui.cpp / page_*.cpp,
// 所以命令行参数(--page/--size/--hover/--click/--exit-after...)的行为完全一致。
//
// 本文件为 UTF-8 编码。

#include "demo.h"

#include "imgui_impl_sdl2.h"
#include "imgui_impl_opengl3.h"
#include <SDL.h>
#include <SDL_opengl.h>
#include <stdio.h>

// ---------------------------------------------------------- SDL 状态 ----

static SDL_Window*   g_window = nullptr;
static float         g_dpi_scale = 1.0f;   // 与 ImGui 主视口的 DpiScale 同源

// ---- 标题栏按钮的动作: 界面代码不直接操作窗口 ----
void DemoWindowMinimize()
{
    if (g_window)
        SDL_MinimizeWindow(g_window);
}

void DemoWindowToggleMaximize()
{
    if (!g_window)
        return;
    const bool maximize = (SDL_GetWindowFlags(g_window) & SDL_WINDOW_MAXIMIZED) == 0;
    if (maximize)
        SDL_MaximizeWindow(g_window);
    else
        SDL_RestoreWindow(g_window);
    // X11 下窗口状态事件稍后才到, 先按请求更新一次字形, 事件循环里再校准
    Fluent::TitleBarSetMaximized(maximize);
}

void DemoWindowClose()
{
    SDL_Event ev;
    SDL_zero(ev);
    ev.type = SDL_QUIT;
    SDL_PushEvent(&ev);
}

// ---------------------------------------------------------- 标题栏命中 ----
// 与 platform/win32_title_bar.cpp 的 WM_NCHITTEST 对应: 无系统边框的窗口靠它把
// 标题栏还给窗口管理器拖动, 并把四周一小圈还原成可缩放边缘。矩形由
// Fluent::TitleBarGetHits() 提供, 是上一帧 ImGui 坐标系里的值; 未开多视口时
// ImGui 主视口原点在客户区左上角 (0,0), 与 SDL 的窗口坐标一致。

static bool PtIn(const ImVec2& mn, const ImVec2& mx, float x, float y)
{
    return x >= mn.x && x < mx.x && y >= mn.y && y < mx.y;
}

static SDL_HitTestResult SDLCALL TitleBarHitTest(SDL_Window* win, const SDL_Point* area, void*)
{
    const bool maximized = (SDL_GetWindowFlags(win) & SDL_WINDOW_MAXIMIZED) != 0;

    // 缩放边缘先判, 放在标题栏之前: 否则顶部那一条会被标题栏吞掉, 没法往上拖
    if (!maximized)
    {
        int w = 0, h = 0;
        SDL_GetWindowSize(win, &w, &h);
        const int border = (int)(6.0f * g_dpi_scale + 0.5f);
        if (border > 0 && w > border * 2 && h > border * 2)
        {
            const bool left   = area->x < border;
            const bool right  = area->x >= w - border;
            const bool top    = area->y < border;
            const bool bottom = area->y >= h - border;
            if (top && left)     return SDL_HITTEST_RESIZE_TOPLEFT;
            if (top && right)    return SDL_HITTEST_RESIZE_TOPRIGHT;
            if (bottom && left)  return SDL_HITTEST_RESIZE_BOTTOMLEFT;
            if (bottom && right) return SDL_HITTEST_RESIZE_BOTTOMRIGHT;
            if (left)            return SDL_HITTEST_RESIZE_LEFT;
            if (right)           return SDL_HITTEST_RESIZE_RIGHT;
            if (top)             return SDL_HITTEST_RESIZE_TOP;
            if (bottom)          return SDL_HITTEST_RESIZE_BOTTOM;
        }
    }

    Fluent::TitleBarHits hits;
    if (Fluent::TitleBarGetHits(&hits))
    {
        const float x = (float)area->x;
        const float y = (float)area->y;
        if (PtIn(hits.bar_min, hits.bar_max, x, y))
        {
            // 三个按钮让给 ImGui(它们要自己响应点击), 其余整条都可拖动
            const bool on_button =
                PtIn(hits.min_min, hits.min_max, x, y) ||
                PtIn(hits.max_min, hits.max_max, x, y) ||
                PtIn(hits.close_min, hits.close_max, x, y);
            return on_button ? SDL_HITTEST_NORMAL : SDL_HITTEST_DRAGGABLE;
        }
    }
    return SDL_HITTEST_NORMAL;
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

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS) != 0)
    {
        fprintf(stderr, "SDL_Init 失败: %s\n", SDL_GetError());
        return 1;
    }

    // OpenGL 3.0 上下文(ImGui OpenGL3 后端); macOS 要求 3.2 核心配置
#if defined(__APPLE__)
    const char* glsl_version = "#version 150";
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, SDL_GL_CONTEXT_FORWARD_COMPATIBLE_FLAG);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 2);
#else
    const char* glsl_version = "#version 130";
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, 0);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
#endif
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 0);
    SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 0);

    g_dpi_scale = ImGui_ImplSDL2_GetContentScaleForDisplay(0);
    if (g_dpi_scale <= 0.0f)
        g_dpi_scale = 1.0f;

    const int win_w = g_opt.w > 0 ? g_opt.w : (int)(980 * g_dpi_scale);
    const int win_h = g_opt.h > 0 ? g_opt.h : (int)(720 * g_dpi_scale);
    const int win_x = g_opt.x >= 0 ? g_opt.x : 100;
    const int win_y = g_opt.y >= 0 ? g_opt.y : 100;

    // 无系统边框, 由 Fluent::TitleBar 自绘; 拖动/缩放靠上面的命中测试还回去
    const Uint32 flags = SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_BORDERLESS;
    SDL_Window* window = SDL_CreateWindow("Dear ImGui - WinUI 3 控件库演示", win_x, win_y, win_w, win_h, flags);
    if (!window)
    {
        fprintf(stderr, "SDL_CreateWindow 失败: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }
    g_window = window;
    SDL_SetWindowMinimumSize(window, 480, 320);
    if (SDL_SetWindowHitTest(window, TitleBarHitTest, nullptr) != 0)
    {
        // Wayland 等后端不支持命中测试时退回系统标题栏: 界面内仍会画自绘标题栏, 但至少窗口能拖能缩
        fprintf(stderr, "提示: 当前平台不支持窗口命中测试(SDL_SetWindowHitTest: %s), 改用系统标题栏。\n",
                SDL_GetError());
        SDL_SetWindowBordered(window, SDL_TRUE);
    }

    SDL_GLContext gl_context = SDL_GL_CreateContext(window);
    if (!gl_context)
    {
        fprintf(stderr, "SDL_GL_CreateContext 失败: %s\n", SDL_GetError());
        SDL_DestroyWindow(window);
        g_window = nullptr;
        SDL_Quit();
        return 1;
    }
    SDL_GL_MakeCurrent(window, gl_context);
    SDL_GL_SetSwapInterval(1); // 垂直同步
    g_dpi_scale = ImGui_ImplSDL2_GetContentScaleForWindow(window);
    if (g_dpi_scale <= 0.0f)
        g_dpi_scale = 1.0f;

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
    style.ScaleAllSizes(g_dpi_scale);           // 非字体度量按 DPI 缩放(1.93 字体由 FontScaleDpi 负责)
    style.FontScaleDpi = g_dpi_scale;
    io.ConfigDpiScaleFonts = true;
    Fluent::LoadFonts(16.0f, true);             // 按平台探测系统字体(Linux: DejaVu/Noto + CJK)

    ImGui_ImplSDL2_InitForOpenGL(window, gl_context);
    ImGui_ImplOpenGL3_Init(glsl_version);

    ProbeSetTarget(g_opt.click ? g_opt.click : g_opt.hover);

    bool done = false;
    while (!done)
    {
        SDL_Event event;
        while (SDL_PollEvent(&event))
        {
            ImGui_ImplSDL2_ProcessEvent(&event);
            if (event.type == SDL_QUIT)
                done = true;
            else if (event.type == SDL_WINDOWEVENT &&
                     event.window.windowID == SDL_GetWindowID(window))
            {
                if (event.window.event == SDL_WINDOWEVENT_CLOSE)
                    done = true;
                else if (event.window.event == SDL_WINDOWEVENT_MAXIMIZED)
                    Fluent::TitleBarSetMaximized(true);
                else if (event.window.event == SDL_WINDOWEVENT_RESTORED)
                    Fluent::TitleBarSetMaximized(false);
            }
        }
        if (done)
            break;

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplSDL2_NewFrame();

        // 合成鼠标: 事件只写进 ImGui 的队列, 真实光标一动不动。
        ProbeInject(io);

        ImGui::NewFrame();

        DrawFluentDemo();

        if (ProbeFailed())
            done = true; // 再等下去也没有意义

        ImGui::Render();
        const float v = g_demo.dark_theme ? 0.075f : 0.88f;
        int drawable_w = 0, drawable_h = 0;
        SDL_GL_GetDrawableSize(window, &drawable_w, &drawable_h);
        glViewport(0, 0, drawable_w, drawable_h);
        glClearColor(v, v, v, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        SDL_GL_SwapWindow(window);

        if (g_opt.exit_after > 0.0f && ImGui::GetTime() >= g_opt.exit_after)
            done = true;
    }

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplSDL2_Shutdown();
    ImGui::DestroyContext();

    SDL_GL_DeleteContext(gl_context);
    SDL_DestroyWindow(window);
    g_window = nullptr;
    SDL_Quit();
    return ProbeExitCode();
}
