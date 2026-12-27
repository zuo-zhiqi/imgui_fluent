// examples/im_fluent_demo/demo.h - 演示程序各文件共享的状态与入口
#ifndef IM_FLUENT_DEMO_DEMO_H
#define IM_FLUENT_DEMO_DEMO_H

#include "imgui.h"
#include "im_fluent.h"

// demo 里大量显式宽度/高度/间距按 1x 字体排版编写; 高 DPI 下必须一起放大。
// 口径与 Fluent 内部的 Sc() 一致: 逻辑像素 * 当前全局字体缩放。
inline float DemoSc(float logical)
{
    const float base = ImGui::GetStyle().FontSizeBase;
    return base > 0.0f ? logical * (ImGui::GetFontSize() / base) : logical;
}

// ---- 脚本化运行的参数(demo_options.cpp 解析) ----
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
    float       scroll     = -1.0f;    // >=0 时强制内容列滚到该偏移, 用于截取折叠线以下的区域
};
extern DemoOptions g_opt;

// ---- 页面之间共享的控件状态(定义在 demo_ui.cpp) ----
struct DemoState {
    bool  dark_theme        = true;
    bool  check_auto_update = true;
    bool  check_analytics   = false;
    bool  switch_notify     = true;
    bool  switch_anim       = false;
    bool  togglebtn         = false;
    bool  menu_new          = false;
    int   radio             = 1;
    int   combo_theme       = 0;
    int   volume            = 62;
    int   clicks            = 0;
    int   nb_count          = 3;
    int   drag_n            = 40;
    int   list_sel          = 1;
    int   tab               = 0;
    int   nav_page          = 0;
    int   progress_dir      = 1;
    float opacity           = 75.0f;
    float progress          = 0.0f;
    float nb_zoom           = 1.0f;
    float drag_x            = 12.5f;
    float accent_col[3]     = { 0x00 / 255.0f, 0x78 / 255.0f, 0xD4 / 255.0f };
    float tint_col[4]       = { 0.10f, 0.70f, 0.35f, 1.0f };
    float plot[64]          = {};
    char  name[64]          = "张三";
    char  desc[256]         = "在 WinUI 3 风格控件库里输入多行文本。";
    char  rename[64]        = "readme.md";
    char  cfg_path[512]     = "";
    // ---- 扩展页 ----
    bool  ext_multi[4]      = { true, false, true, false };
    int   ext_cal_y         = 2026;
    int   ext_cal_m         = 10;
    int   ext_cal_d         = 21;
    int   ext_roller        = 1;
    int   ext_suggest_sel   = -1;
    int   ext_crumb         = 0;
    float ext_lcd           = 1234.5f;
    ImGuiKeyChord ext_hotkey = ImGuiMod_Ctrl | ImGuiKey_S;
    char  ext_suggest[64]   = "fl";
    Fluent::DialogResult last_result = Fluent::DialogResult::None;
    // ---- 全部控件页 ----
    int    all_input_int    = 42;
    float  all_input_float  = 12.5f;
    double all_input_double = 3.14159;
    int    all_combo        = 0;
    bool   all_rb_bool_a    = true;
    bool   all_rb_bool_b    = false;
    bool   all_list_a       = true;
    bool   all_list_b       = false;
    bool   all_tab_close    = true;
    char   all_password[64] = "s3cr3t";
    char   all_search[64]   = "flu";
    int    all_search_sel   = -1;
};
extern DemoState g_demo;

// ---- 主窗口动作(main.cpp / main_sdl.cpp 按平台实现; 界面代码不直接碰窗口句柄) ----
void DemoWindowMinimize();
void DemoWindowToggleMaximize();
void DemoWindowClose();

// ---- 界面入口 ----
void DrawFluentDemo();

// 每个导航页一个文件(内容/顺序与拆分前一致)
void DrawHomePage();
void DrawComponentsPage();
void DrawInputPage();
void DrawViewsPage();
void DrawSettingsPage();
void DrawNotificationsPage();
void DrawExtendedPage();
void DrawAllControlsPage();
void DrawNewControlsPage();

// 多个页面复用的卡片
void DrawAppearanceCard();
void DrawSelectionCard();

// ---- 脚本探针(demo_probe.cpp) ----
void DemoMark(const char* key);                  // 紧跟在目标控件之后调用
void ProbeSetTarget(const char* key);            // 设置要悬停/点击的 KEY
void ProbeInject(ImGuiIO& io);                   // 每帧 NewFrame 之前注入鼠标事件
bool ProbeFailed();                              // 30 帧内没找到目标(打印一次并置退出码 3)
int  ProbeExitCode();
void ProbePrintList();

// ---- 命令行(demo_options.cpp) ----
bool DemoParseArgs(int argc, char** argv);

#endif // IM_FLUENT_DEMO_DEMO_H
