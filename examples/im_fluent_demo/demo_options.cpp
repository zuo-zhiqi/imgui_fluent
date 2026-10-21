// examples/im_fluent_demo/demo_options.cpp - 命令行参数解析
#include "demo.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

DemoOptions g_opt;

// 把 "--name=value" 拆出 value; 不是这个 name 就返回 nullptr
static const char* OptValue(const char* arg, const char* name)
{
    const size_t n = strlen(name);
    if (strncmp(arg, name, n) != 0 || arg[n] != '=')
        return nullptr;
    return arg + n + 1;
}

bool DemoParseArgs(int argc, char** argv)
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
        else if ((v = OptValue(a, "--scroll")) != nullptr)  { g_opt.scroll = (float)atof(v); }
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
