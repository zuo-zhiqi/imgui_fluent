// examples/im_fluent_demo/demo_probe.cpp - 脚本探针: KEY 登记与鼠标事件注入
#include "demo.h"

#include <stdio.h>
#include <string.h>

namespace {

// 目标控件的矩形登记表。界面每帧重画时把想暴露的控件标上 KEY,
// 主循环再把鼠标事件注入到它的中心 —— 合成的鼠标事件只进 ImGui 的事件队列,
// 不动系统光标, 因此不会误点到用户别的窗口上。
struct Probe {
    const char* want = nullptr;    // 要定位的 KEY
    ImVec2      min, max;
    bool        found = false;
    int         frames = 0;        // 找到之后又跑了多少帧
};

// KEY -> 界面上的中文标签, 只给 --probe-list 用
struct ProbeKey { const char* key; const char* label; };
const ProbeKey kProbeKeys[] = {
    { "nav-components",    "导航: 组件" },
    { "nav-views",         "导航: 视图" },
    { "nav-extended",      "导航: 扩展" },
    { "nav-all",           "导航: 全部控件" },
    { "nav-new",           "导航: 新增控件" },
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
    { "msgbar-show",       "扩展: 顶部成功消息条" },
    { "calendar-open",     "扩展: 日期选择框" },
    { "tool-refresh",      "扩展: 工具栏刷新按钮" },
    { "all-btn",           "全部控件: 标准按钮" },
    { "all-checkbox",      "全部控件: 复选框" },
    { "all-toast",         "全部控件: Toast 按钮区" },
    { "all-popup",         "全部控件: 弹出菜单按钮" },
    { "all-dialog-open",   "全部控件: 是/否 对话框按钮" },
};

Probe g_probe;
bool  g_logged  = false;
bool  g_pressed = false;
int   g_exit_rc = 0;   // 非 0 说明脚本要求的控件没找到

} // namespace

void DemoMark(const char* key)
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

void ProbeSetTarget(const char* key)
{
    g_probe.want = key;
}

void ProbeInject(ImGuiIO& io)
{
    if (g_probe.want == nullptr || !g_probe.found)
        return;
    // 用的是上一帧量到的矩形, 版面静止时两帧之间没有差别。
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
            if (!g_pressed)
            {
                g_pressed = true;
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

bool ProbeFailed()
{
    if (g_probe.want == nullptr || g_probe.found || ImGui::GetFrameCount() <= 30)
        return false;
    if (!g_logged)
    {
        g_logged = true;
        g_exit_rc = 3;
        fprintf(stderr, "probe: 控件 '%s' 在当前页面上不存在(30 帧内没被标记到)\n", g_probe.want);
        fflush(stderr);
    }
    return true; // 再等下去也没有意义
}

int ProbeExitCode()
{
    return g_exit_rc;
}

void ProbePrintList()
{
    for (const ProbeKey& k : kProbeKeys)
        printf("%-18s %s\n", k.key, k.label);
}
