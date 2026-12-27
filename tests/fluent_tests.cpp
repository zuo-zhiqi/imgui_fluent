// tests/fluent_tests.cpp - 无渲染器单元测试(不需要窗口/GPU, 由 ctest 以 fluent_tests 运行)
//
//   cmake -S fluent -B build -DFLUENT_BUILD_TESTS=ON && cmake --build build && ctest --test-dir build
//
// 覆盖: 主题令牌的实测取值 / Settings 的 JSON 语义与落盘 / 动画状态表的收敛与回收 /
//       全部控件在无渲染后端下跑若干帧不出断言 / Toast 与 MessageBar 队列 / Dialog 开关 / 标题栏命中矩形。
// 断言失败会打印 文件:行号 与表达式, 全部跑完后以非 0 退出码结束。

#include "im_fluent_internal.h" // 白盒访问 Detail::AnimationStore(必须先于 imgui.h, 它要定义数学运算符宏)
#include "im_fluent.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <cmath> // std::isnan: MinGW 的 <math.h> 顺带提供了它, MSVC 只在 <cmath> 里给
#include <climits>

namespace {

int g_checks = 0;
int g_fails  = 0;

void Fail(const char* file, int line, const char* expr)
{
    ++g_fails;
    printf("FAIL  %s:%d  %s\n", file, line, expr);
}

#define CHECK(expr)                                        \
    do {                                                   \
        ++g_checks;                                        \
        if (!(expr))                                       \
            Fail(__FILE__, __LINE__, #expr);               \
    } while (0)

#define CHECK_NEAR(a, b, eps)                              \
    do {                                                   \
        ++g_checks;                                        \
        const double _x = (double)(a), _y = (double)(b);   \
        if (!(fabs(_x - _y) <= (double)(eps)))             \
            Fail(__FILE__, __LINE__, #a " ~= " #b);        \
    } while (0)

// 跑一组用例, 顺带打印进度(崩溃时这行日志就是现场)
void Run(const char* name, void (*fn)())
{
    const int checks = g_checks;
    const int fails = g_fails;
    printf("-- %s\n", name);
    fn();
    printf("   %d checks, %d failed\n", g_checks - checks, g_fails - fails);
}

bool ColorEq(const ImVec4& a, float r, float g, float b, float w)
{
    return fabsf(a.x - r) < 0.001f && fabsf(a.y - g) < 0.001f && fabsf(a.z - b) < 0.001f && fabsf(a.w - w) < 0.001f;
}

bool ColorValid(const ImVec4& c)
{
    return c.x >= 0.0f && c.x <= 1.0f && c.y >= 0.0f && c.y <= 1.0f &&
           c.z >= 0.0f && c.z <= 1.0f && c.w >= 0.0f && c.w <= 1.0f;
}

// ---------------------------------------------------------------- 上下文 ----

// 无后端的最小 ImGui 上下文: NewFrame 里 g.Time 仍按 DeltaTime 前进, 所以动画可测。
struct HeadlessCtx {
    HeadlessCtx(bool dark = true)
    {
        ImGui::CreateContext();
        ImGuiIO& io = ImGui::GetIO();
        io.DisplaySize = ImVec2(1280.0f, 720.0f);
        io.DeltaTime   = 1.0f / 60.0f;
        io.IniFilename = nullptr;
        io.Fonts->AddFontDefault();
        // 没有渲染后端 = 没有 RendererHasTextures 标志, ImGui 走旧的字库打包路径,
        // 要求应用自己把图集建出来; 漏了这一步 NewFrame 里会直接报字体错误。
        io.Fonts->Build();
        Fluent::ApplyTheme(dark);
    }
    ~HeadlessCtx() { ImGui::DestroyContext(); }
};

// ==================================================================== 主题 ====

void TestThemeTokens()
{
    HeadlessCtx ctx(true);
    Fluent::ApplyTheme(true);
    const Fluent::Palette& p = Fluent::g_palette;

    // WinUI 3 深色档的实测量值: 强调色是系统蓝 0078D4, 正文白@88%
    CHECK(ColorEq(p.Accent, 0x00 / 255.0f, 0x78 / 255.0f, 0xD4 / 255.0f, 1.0f));
    CHECK(ColorEq(p.TextPrimary, 1, 1, 1, 0.88f));
    CHECK(ColorEq(p.TextSecondary, 1, 1, 1, 0.60f));
    CHECK(ColorEq(p.ControlBorderBottom, 0, 0, 0, 0.45f)); // 底部加粗描边: 深色下用黑
    CHECK(ColorEq(p.AccentText, 0x4C / 255.0f, 0xC2 / 255.0f, 0xFF / 255.0f, 1.0f));

    // 悬停/按压由强调色往白混, 亮度必须逐级上升
    CHECK(Fluent::Detail::Luminance(p.AccentHover) > Fluent::Detail::Luminance(p.Accent));
    CHECK(Fluent::Detail::Luminance(p.AccentPressed) > Fluent::Detail::Luminance(p.AccentHover));

    // 语义色四者互不相同且都不透明
    CHECK(p.Success.x != p.Warning.x && p.Warning.x != p.Error.x && p.Error.z != p.Info.z);
    CHECK(p.Success.w == 1.0f && p.Warning.w == 1.0f && p.Error.w == 1.0f);

    Fluent::ApplyTheme(false);
    const Fluent::Palette& l = Fluent::g_palette;
    CHECK(ColorEq(l.Accent, 0x00 / 255.0f, 0x5F / 255.0f, 0xB8 / 255.0f, 1.0f)); // 浅色档更深的蓝
    CHECK(ColorEq(l.TextPrimary, 0, 0, 0, 0.87f));
    CHECK(ColorEq(l.ControlBorderBottom, 0, 0, 0, 0.12f));

    // 踩过的坑: 浅色下面板近白, 选中底色若沿用 ControlFill(白@0.80) 就完全看不见
    const float panel = Fluent::Detail::Luminance(l.CardBackground);
    CHECK(Fluent::Detail::Luminance(l.SelectionFill) < panel - 0.05f);
    CHECK(Fluent::Detail::Luminance(l.SubtleHover) < panel);

    // 两套主题的全部令牌都得落在 [0,1](Mix 的 alpha 合成写错会溢出成 NaN)
    const ImVec4* tokens = reinterpret_cast<const ImVec4*>(&l);
    for (int n = 0; n < (int)sizeof(Fluent::Palette) / (int)sizeof(ImVec4); ++n)
    {
        const ImVec4& c = tokens[n];
        CHECK(ColorValid(c));
        CHECK(!std::isnan(c.x) && !std::isnan(c.w));
    }
}

void TestThemeStyleWiring()
{
    HeadlessCtx ctx(true);
    Fluent::ApplyTheme(true);
    const ImGuiStyle& st = ImGui::GetStyle();
    const Fluent::Palette& p = Fluent::g_palette;

    // 原生控件也要吃到 Fluent 取值, 而不是留着 ImGui 默认色
    CHECK(st.FrameRounding == 4.0f);
    CHECK(st.WindowRounding == 8.0f);
    CHECK(st.TabRounding == 4.0f);
    CHECK(st.ScrollbarSize == 10.0f);
    CHECK(st.Colors[ImGuiCol_Button] == p.ControlFill);
    CHECK(st.Colors[ImGuiCol_ButtonHovered] == p.ControlFillHover);
    CHECK(st.Colors[ImGuiCol_CheckMark] == p.Accent);
    CHECK(st.Colors[ImGuiCol_TabSelected] == p.SelectionFill);
    CHECK(st.Colors[ImGuiCol_Separator] == p.Divider);
    CHECK(st.Colors[ImGuiCol_ModalWindowDimBg].w > 0.3f);   // 模态必须有遮罩
    CHECK(st.Colors[ImGuiCol_ChildBg].w == 0.0f);           // 容器默认透明
    CHECK(st.WindowPadding.x == 16.0f && st.ItemSpacing.y == 8.0f);

    // 度量默认值即 WinUI 规范值
    CHECK(Fluent::g_metrics.ControlHeight == 32.0f);
    CHECK(Fluent::g_metrics.CornerRadius == 4.0f);
    CHECK(Fluent::g_metrics.OverlayCornerRadius == 8.0f);
    CHECK(Fluent::g_metrics.CheckSize == 20.0f);
    CHECK(Fluent::g_metrics.SwitchW == 40.0f && Fluent::g_metrics.SwitchH == 20.0f);

    // Sc() 按字号缩放。字号只在帧内有效(帧外 g.FontSize 还没刷出来), 所以要开帧测。
    float sc13 = 0.0f, sc26 = 0.0f;
    ImGuiStyle& sty = ImGui::GetStyle();
    const float base_backup = sty.FontSizeBase;
    sty.FontSizeBase = 13.0f;
    ImGui::NewFrame(); ImGui::Begin("t");
    CHECK(Fluent::Detail::Sc(0.0f) == 0.0f);
    CHECK(Fluent::Detail::Sc(2.0f) > Fluent::Detail::Sc(1.0f));
    sc13 = Fluent::Detail::Sc(10.0f);
    ImGui::End(); ImGui::EndFrame();
    sty.FontSizeBase = 26.0f;
    ImGui::NewFrame(); ImGui::Begin("t");
    sc26 = Fluent::Detail::Sc(10.0f);
    ImGui::End(); ImGui::EndFrame();
    sty.FontSizeBase = base_backup;
    CHECK(sc13 > 0.0f);
    CHECK_NEAR(sc26, sc13 * 2.0f, 0.01f);
}

void TestThemeMixHelpers()
{
    HeadlessCtx ctx(true);
    using namespace Fluent::Detail;
    const ImVec4 o(0, 0, 0, 1), w(1, 1, 1, 1);
    CHECK(Mix(o, w, 0.0f) == o);
    CHECK(Mix(o, w, 1.0f) == w);
    CHECK_NEAR(Mix(o, w, 0.5f).x, 0.5f, 0.001f);
    // 半透明目标: 结果 alpha 线性插值, 颜色按"目标覆盖源"合成而不是被稀释
    // (Mix 走预乘路径: 从全透明黑起一半的红, 得到的是 alpha=0.25 的纯红, 不是发灰的 0.5 红)
    const ImVec4 clear(0, 0, 0, 0), half(1, 0, 0, 0.5f);
    const ImVec4 m = Mix(clear, half, 0.5f);
    CHECK_NEAR(m.w, 0.25f, 0.001f);
    CHECK_NEAR(m.x, 1.0f, 0.001f);
    CHECK(Luminance(w) > Luminance(o));
    CHECK_NEAR(Luminance(ImVec4(1, 1, 1, 1)), 1.0f, 0.001f);

    // WithAlpha 不改颜色只改 alpha
    const ImVec4 a = WithAlpha(w, 0.3f);
    CHECK(a.x == 1.0f && a.w == 0.3f);

    // Mix2 给同一控件的不同通道产出互不相同的键
    CHECK(Mix2(1, 1) != Mix2(1, 2));
    CHECK(Mix2(1, 2) != Mix2(2, 1));
    CHECK(Mix2(7, 3) == Mix2(7, 3));

    // EaseTo 的收敛与"足够接近就吸附"
    float v = 0.0f;
    for (int n = 0; n < 200; ++n)
        EaseTo(v, 1.0f, 20.0f, 1.0f / 60.0f);
    CHECK(v == 1.0f);
    float v2 = 0.5f;
    EaseTo(v2, 0.5f, 20.0f, 1.0f / 60.0f);
    CHECK(v2 == 0.5f);

    // UTF-8 编码: 单字节 / 双字节 / 三字节
    char buf[8];
    EncodeUtf8('A', buf);            CHECK(strlen(buf) == 1);
    EncodeUtf8(0x00E9, buf);         CHECK(strlen(buf) == 2);
    EncodeUtf8(0x4E2D, buf);         CHECK(strlen(buf) == 3 && (unsigned char)buf[0] == 0xE4);
}

// ================================================================= Settings ====

void TestSettingsMemory()
{
    Fluent::Settings s;
    CHECK(s.Entries.empty());
    CHECK(!s.Has("nope"));

    s.SetBool("theme.dark", true);
    s.SetInt("window.w", 1280);
    s.SetFloat("ui.scale", 1.25);
    s.SetString("profile.name", "zuo");

    CHECK(s.Has("theme.dark") && s.GetBool("theme.dark", false) == true);
    CHECK(s.GetInt("window.w", 0) == 1280);
    CHECK_NEAR(s.GetFloat("ui.scale", 0.0), 1.25, 1e-9);
    CHECK(strcmp(s.GetString("profile.name", ""), "zuo") == 0);
    CHECK(s.Dirty());
    s.MarkClean();
    CHECK(!s.Dirty());

    // 读不到的键回落到默认值
    CHECK(s.GetBool("missing", true) == true);
    CHECK(s.GetInt("missing", -7) == -7);
    CHECK(strcmp(s.GetString("missing", "fallback"), "fallback") == 0);

    // 类型不符时的安全转换: 数字按 !=0 当 bool, 其余退回默认值而不是崩
    s.SetBool("from_int", s.GetInt("window.w", 0) != 0);
    CHECK(s.GetBool("from_int", false) == true);
    CHECK(s.GetString("window.w", "d") == nullptr ? false : strcmp(s.GetString("window.w", "d"), "d") == 0);
    CHECK_NEAR(s.GetFloat("window.w", 0.0), 1280.0, 1e-9); // 整数可当浮点读

    // 重复 Set 覆盖旧值, 不追加条目
    const int before = s.Entries.size();
    s.SetInt("window.w", 800);
    CHECK(s.Entries.size() == before);
    CHECK(s.GetInt("window.w", 0) == 800);

    s.Clear();
    CHECK(s.Entries.empty() && !s.Has("theme.dark"));

    // 超长字符串被截断但仍以 NUL 结尾(不能越界写)
    char big[400];
    memset(big, 'x', sizeof(big) - 1);
    big[sizeof(big) - 1] = 0;
    s.SetString("big", big);
    CHECK(strlen(s.GetString("big", "")) < sizeof(Fluent::Settings::Entry::s));
    s.Clear();

    // 超长键同理
    s.SetString(big, "v");
    CHECK(s.Entries.size() == 1);
    CHECK(strlen(s.Entries[0].key) < sizeof(Fluent::Settings::Entry::key));
}

void TestSettingsJson()
{
    Fluent::Settings s;
    s.SetBool("a", true);
    s.SetInt("b", -42);
    s.SetFloat("c", 0.5);
    s.SetString("d", "he said \"hi\"\nnl\\tab\tx");

    char buf[1024];
    const int need = s.ToJson(buf, sizeof(buf));
    CHECK(need > 0 && need < (int)sizeof(buf));
    CHECK(strstr(buf, "\"a\": true") != nullptr);
    CHECK(strstr(buf, "\"b\": -42") != nullptr);
    CHECK(strstr(buf, "\\\"hi\\\"") != nullptr);  // 引号转义
    CHECK(strstr(buf, "\\n") != nullptr);        // 换行转义
    CHECK(strstr(buf, "\\\\") != nullptr);       // 反斜杠转义

    // ToJson 走 snprintf 协议: 缓冲区不够时返回需要的字节数, 且写入内容有 NUL 结尾
    char small_[8];
    const int need2 = s.ToJson(small_, sizeof(small_));
    CHECK(need2 > (int)sizeof(small_));
    CHECK(strlen(small_) < sizeof(small_));

    // 往返一致
    Fluent::Settings r;
    CHECK(r.Parse(buf));
    CHECK(r.GetBool("a", false) == true);
    CHECK(r.GetInt("b", 0) == -42);
    CHECK_NEAR(r.GetFloat("c", 0.0), 0.5, 1e-9);
    CHECK(strcmp(r.GetString("d", ""), "he said \"hi\"\nnl\\tab\tx") == 0);

    // 中文按 UTF-8 原样往返(不是 \u 转义), 且 Parse 能读回来
    Fluent::Settings zh;
    zh.SetString("k", "\xE4\xB8\xAD\xE6\x96\x87");
    CHECK(zh.ToJson(buf, sizeof(buf)) > 0);
    Fluent::Settings zr;
    CHECK(zr.Parse(buf));
    CHECK(strcmp(zr.GetString("k", ""), "\xE4\xB8\xAD\xE6\x96\x87") == 0);

    // \uXXXX 与代理对
    Fluent::Settings u;
    CHECK(u.Parse("{ \"a\": \"\\u4e2d\\u6587\", \"b\": \"\\uD83D\\uDE00\" }"));
    CHECK(strcmp(u.GetString("a", ""), "\xE4\xB8\xAD\xE6\x96\x87") == 0);
    CHECK(strcmp(u.GetString("b", ""), "\xF0\x9F\x98\x80") == 0);

    // 合法 JSON: 空白、科学计数、负数、小数
    Fluent::Settings sci;
    CHECK(sci.Parse("{\n  \"e\" : 1e3 ,\n  \"f\": -7 , \"g\": 0.25 \n}"));
    CHECK_NEAR(sci.GetFloat("e", 0.0), 1000.0, 1e-9);
    CHECK(sci.GetInt("f", 0) == -7);
    CHECK_NEAR(sci.GetFloat("g", 0.0), 0.25, 1e-9);
}

void TestSettingsRejectsBadJson()
{
    Fluent::Settings good;
    good.SetInt("keep", 1);

    const char* bad[] = {
        "",                     // 空
        "  ",                   // 只有空白
        "not json",             // 不以 { 开头
        "{",                    // 截断
        "{ \"a\" }",            // 缺 : 和值
        "{ \"a\": }",           // 缺值
        "{ \"a\": null }",      // 表里没有空值类型
        "{ \"a\": 1, }",        // 尾逗号
        "{ \"a\": 1 \"b\": 2 }",// 缺逗号
        "{ \"a\": [1,2] }",     // 不支持数组
        "{ \"a\": {\"b\":1} }", // 不支持嵌套
        "{ \"a: 1 }",           // 键没闭合
        "{ \"a\": 1",           // 对象没闭合
        "{ \"a\": +7 }",        // JSON 不允许 + 前缀
        "{ \"a\": 01 }",        // 不允许前导 0
        "{ \"a\": 1-2 }",       // 数字里夹分隔符
        "{ \"a\": 1e }",        // 指数缺数字
        "{ \"a\": .5 }",        // 小数点前缺整数
        "{ \"a\": 1 } trailing",// 对象后的尾随内容
        "{ \"a\": 1, \"a\": 2 }",// 重复键
    };
    for (const char* text : bad)
    {
        Fluent::Settings s;
        s.SetInt("pre", 9);
        CHECK(!s.Parse(text));
        // 失败必须整份作废: 既不能装进半截数据, 也不能把原内容清空
        CHECK(s.GetInt("pre", 0) == 9);
        CHECK(!s.Has("a"));
        CHECK(!good.Parse(text));
        CHECK(good.GetInt("keep", 0) == 1);
    }

    // 空对象合法, 且会清空
    Fluent::Settings s2;
    s2.SetInt("x", 1);
    CHECK(s2.Parse("{}"));
    CHECK(s2.Entries.empty());
}

const char* TempPath(const char* name)
{
    static char path[512];
    const char* tmp = getenv("TEMP");
    if (tmp == nullptr) tmp = getenv("TMP");
    if (tmp == nullptr)
        ImFormatString(path, sizeof(path), "./%s", name);
    else
        ImFormatString(path, sizeof(path), "%s\\%s", tmp, name);
    return path;
}

void TestSettingsDisk()
{
    const char* file = TempPath("fluent_tests_settings.json");
    remove(file);

    Fluent::Settings s;
    s.SetBool("theme.dark", false);
    s.SetInt("win.w", 1024);
    s.SetString("note", "\xE6\xB5\x8B\xE8\xAF\x95"); // 测试
    CHECK(s.Save(file));
    CHECK(s.Dirty());       // Save 不改脏标记, 由调用方决定何时 MarkClean
    s.MarkClean();

    Fluent::Settings r;
    CHECK(r.Load(file));
    CHECK(r.GetBool("theme.dark", true) == false);
    CHECK(r.GetInt("win.w", 0) == 1024);
    CHECK(strcmp(r.GetString("note", ""), "\xE6\xB5\x8B\xE8\xAF\x95") == 0);
    CHECK(!r.Dirty());      // 刚读进来的内容与磁盘一致

    // 落盘的是标准 JSON, 外部工具可读
    FILE* f = fopen(file, "rb");
    CHECK(f != nullptr);
    if (f) { char head[2] = {}; fread(head, 1, 1, f); fclose(f); CHECK(head[0] == '{'); }

    remove(file);
    Fluent::Settings miss;
    CHECK(!miss.Load(file));              // 文件不存在 -> false, 不崩
    CHECK(miss.Entries.empty());

    // 嵌套目录要逐级建出来
    char deep[512];
    ImFormatString(deep, sizeof(deep), "%s\\fluent_tests_dir\\a\\b\\settings.json", getenv("TEMP") ? getenv("TEMP") : ".");
    Fluent::Settings d;
    d.SetInt("made", 1);
    CHECK(d.Save(deep));
    CHECK(Fluent::Settings::EnsureDirectoryForFile(deep)); // 再建一次应当幂等
    Fluent::Settings dl;
    CHECK(dl.Load(deep));
    CHECK(dl.GetInt("made", 0) == 1);
    remove(deep);
    char rm[600];
    ImFormatString(rm, sizeof(rm), "rmdir /s /q \"%s\\fluent_tests_dir\"", getenv("TEMP") ? getenv("TEMP") : ".");
    system(rm); // 收尾, 不留垃圾

    // DefaultPath 只是拼路径, 不建目录
    char p[512];
    const int n = Fluent::Settings::DefaultPath(p, sizeof(p), "FluentTests");
    CHECK(n > 0 && n == (int)strlen(p) + 1);
    CHECK(strstr(p, "FluentTests") != nullptr);
    CHECK(strstr(p, "settings.json") != nullptr);
    // 缓冲区不够时按 snprintf 的约定: 返回"总共需要多少字节", 且不越界写
    char small_buf[8] = { 'A', 'A', 'A', 'A', 'A', 'A', 'A', '\0' };
    const int need = Fluent::Settings::DefaultPath(small_buf, sizeof(small_buf), "FluentTests");
    CHECK(need > (int)sizeof(small_buf));
    CHECK(strlen(small_buf) < sizeof(small_buf));
    CHECK(Fluent::Settings::DefaultPath(nullptr, 0, "FluentTests") == need); // 允许只做长度探测
}

// ================================================================== 动画 ====

using Fluent::Detail::AnimationStore;

void TestAnimationStore()
{
    AnimationStore st;
    float t = 0.0f;

    // 新通道没有历史, 第一帧直接落在目标上(否则开机时全场会淡入一遍)
    CHECK(st.Ease(100, 1.0f, 20.0f, t) == 1.0f);
    CHECK(st.Slots.size() == 1);
    // 同一帧再取一次: dt=0, 值不动
    CHECK(st.Ease(100, 0.0f, 20.0f, t) == 1.0f);

    // 之后逐帧向目标逼近: 单调不升, 既不越过目标也不会卡在半路(收敛后原地不动是预期)
    float prev = 1.0f;
    float v = 1.0f;
    int steps = 0;
    for (int n = 0; n < 60; ++n)
    {
        t += 1.0f / 60.0f;
        v = st.Ease(100, 0.0f, 20.0f, t);
        CHECK(v <= prev);
        CHECK(v >= 0.0f);
        if (v < prev) ++steps;
        prev = v;
    }
    CHECK(v == 0.0f); // 差值小于阈值就吸附, 不会留一条永远在跑的尾巴
    CHECK(steps > 5);  // 真的一帧帧在动, 不是第二帧就跳到底
    CHECK(steps < 60); // 收敛后不再抖

    // 快慢通道的相对速度
    AnimationStore fast, slow;
    t = 0.0f;
    fast.Ease(1, 1.0f, 40.0f, t); slow.Ease(1, 1.0f, 5.0f, t);
    t += 1.0f / 60.0f;
    const float vf = fast.Ease(1, 0.0f, 40.0f, t);
    const float vs = slow.Ease(1, 0.0f, 5.0f, t);
    CHECK(vf < vs); // rate 大 -> 离目标更近(值更低)

    // 不同键互不干扰
    AnimationStore two;
    two.Ease(1, 1.0f, 20.0f, t);
    two.Ease(2, 0.0f, 20.0f, t);
    CHECK(two.Slots.size() == 2);
    t += 1.0f / 60.0f;
    CHECK(two.Ease(1, 1.0f, 20.0f, t) == 1.0f); // 已到目标的通道不受别的键影响

    // ---- 回收: 空闲超过 kIdleExpire 的通道要被丢掉 ----
    AnimationStore pr;
    t = 0.0f;
    for (int i = 0; i < 64; ++i)
        pr.Ease(1000 + i, 1.0f, 20.0f, t);
    CHECK(pr.Slots.size() == 64);
    t += 3.0f;                      // 只有 1000 这一条后来又被画到
    pr.Ease(1000, 1.0f, 20.0f, t);
    CHECK(pr.Slots.size() == 1);
    CHECK(pr.Slots[0].Key == 1000);

    // 没到期的不能被误删
    AnimationStore keep;
    t = 0.0f;
    keep.Ease(7, 1.0f, 20.0f, t);
    t += AnimationStore::kIdleExpire * 0.5f;
    keep.Ease(7, 1.0f, 20.0f, t);
    t += AnimationStore::kIdleExpire * 0.5f;
    keep.Ease(7, 1.0f, 20.0f, t);
    CHECK(keep.Slots.size() == 1);

    // ---- 上限: 疯狂塞键也不能突破 kMaxSlots ----
    AnimationStore cap;
    t = 0.0f;
    for (int i = 0; i < AnimationStore::kMaxSlots * 3; ++i)
        cap.Ease(50000 + i, 1.0f, 20.0f, t);
    CHECK(cap.Slots.size() <= AnimationStore::kMaxSlots);
    CHECK(cap.Slots.size() == AnimationStore::kMaxSlots);
    // 淘汰的是最久没刷新的, 刚用过的必须还在
    cap.Ease(50000, 1.0f, 20.0f, ++t);
    bool found = false;
    for (const auto& e : cap.Slots)
        if (e.Key == 50000)
            found = true;
    CHECK(found);

    // Prune 之后容量要真的降下来
    t += AnimationStore::kIdleExpire + 1.0f;
    cap.Prune(t);
    CHECK(cap.Slots.empty());
}

void TestAnimationPublicApi()
{
    {
        HeadlessCtx ctx(true);
        Fluent::ResetAnimationStates();
        CHECK(Fluent::AnimationStateCount() == 0);

        // EaseAnim 用 ImGui 时间; NewFrame 里 g.Time 会按 DeltaTime 前进
        for (int n = 0; n < 10; ++n)
        {
            ImGui::NewFrame();
            ImGui::Begin("anim");
            Fluent::Detail::EaseAnim(ImGui::GetID("w"), 1.0f);
            ImGui::End();
            ImGui::Render();
        }
        CHECK(Fluent::AnimationStateCount() >= 1);
    }

    // 换上下文后旧键必须整体作废(键值来自上一个上下文的窗口与 ID 栈, 留着只会串状态)
    {
        HeadlessCtx ctx(true);
        for (int n = 0; n < 2; ++n)
        {
            ImGui::NewFrame();
            ImGui::Begin("x");
            Fluent::Detail::EaseAnim(ImGui::GetID("y"), 1.0f);
            ImGui::End();
            ImGui::Render();
        }
        CHECK(Fluent::AnimationStateCount() == 1);
        Fluent::ResetAnimationStates();
        CHECK(Fluent::AnimationStateCount() == 0);
    }
}

// ================================================================== 控件 ====

void TestAllWidgetsSmoke()
{
    HeadlessCtx ctx(true);
    Fluent::ResetAnimationStates();

    bool check = true, toggle = false;
    int radio = 1, combo_i = 0, li = 0;
    int i32 = 42; float f32 = 0.25f; double f64 = 1.5;
    float col3[3] = { 0.1f, 0.2f, 0.3f }, col4[4] = { 0.9f, 0.8f, 0.7f, 1.0f };
    char text[64] = "hello";
    char multiline[128] = "line1\nline2";
    float plot[8] = { 1, 3, 2, 5, 4, 6, 5, 7 };
    float progress = 0.4f;
    bool dlg_open = false;
    Fluent::DialogResult last_result = Fluent::DialogResult::None;

    const char* const crumb_items[] = { "home", "docs", "fluent" };
    const char* const multi_items[] = { "x", "y", "z" };
    const char* const suggest_items[] = { "fluent", "imgui", "qt" };
    const char* const roller_items[] = { "l", "m", "h" };
    bool multi[3] = { true, false, false };
    char suggest[32] = "fl";
    int suggest_sel = -1;
    int cal_y = 2026, cal_m = 10, cal_d = 21;
    int roller_i = 1;
    ImGuiKeyChord chord = ImGuiMod_Ctrl | ImGuiKey_K;
    float lcd = 1234.5f;
    Fluent::MessageBars().Clear();

    for (int frame = 0; frame < 6; ++frame)
    {
        // 让鼠标在控件上来回, 把 hover/press 两条通道都跑起来
        ImGui::GetIO().AddMousePosEvent(frame % 2 ? 300.0f : 600.0f, frame % 2 ? 200.0f : 400.0f);
        ImGui::NewFrame();

        Fluent::TitleBarConfig tbc;
        tbc.title = "smoke";
        tbc.icon = Fluent::Icon::Home;
        Fluent::TitleBarEvents tbe;
        Fluent::TitleBar(tbc, &tbe);

        ImGui::Begin("smoke");
        Fluent::Text(Fluent::TextVariant::Display, "Display %d", frame);
        Fluent::TextTitle("Title");
        Fluent::TextSubtitle("Subtitle");
        Fluent::TextBody("Body");
        Fluent::TextCaption("Caption");
        Fluent::PushText(Fluent::TextVariant::BodyStrong);
        ImGui::TextUnformatted("strong");
        Fluent::PopText();
        Fluent::ColoredText(Fluent::TextVariant::Body, Fluent::g_palette.Success, "colored");

        Fluent::Button("std");
        Fluent::AccentButton("accent");
        Fluent::SubtleButton("subtle");
        Fluent::HyperlinkButton("link");
        Fluent::ButtonEx("wide", Fluent::ButtonVariant::Standard, ImVec2(-1.0f, 0.0f));
        Fluent::IconButton(Fluent::Icon::Settings, "settings");
        Fluent::ToggleButton("toggle", &toggle, "on", "off");

        Fluent::CheckBox("check", &check);
        Fluent::RadioButton("r0", &radio, 0);
        Fluent::RadioButton("r1", &radio, 1);
        Fluent::RadioButton("r2", radio == 2);
        Fluent::ToggleSwitch("switch", &toggle, "On", "Off");

        Fluent::SliderInt("si", &i32, 0, 100);
        Fluent::SliderFloat("sf", &f32, 0.0f, 1.0f, "%.2f");
        Fluent::DragInt("di", &i32);
        Fluent::DragFloat("df", &f32);
        Fluent::InputInt("ii", &i32);
        Fluent::InputFloat("if", &f32);
        Fluent::InputDouble("id", &f64);
        Fluent::NumberInt("ni", &i32, 1, 0, 100);
        Fluent::NumberFloat("nf", &f32, 0.5f, 0.0f, 10.0f);
        Fluent::InputText("txt", text, sizeof(text));
        Fluent::InputTextMultiline("multi", multiline, sizeof(multiline));

        if (Fluent::BeginCombo("combo", "item0"))
        {
            for (int n = 0; n < 3; ++n)
            {
                char label[16];
                ImFormatString(label, sizeof(label), "item%d", n);
                if (ImGui::Selectable(label, combo_i == n)) combo_i = n;
            }
            Fluent::EndCombo();
        }
        Fluent::ColorEdit3("c3", col3);
        Fluent::ColorEdit4("c4", col4);
        Fluent::ColorPicker3("p3", col3);

        if (Fluent::BeginListBox("list"))
        {
            for (int n = 0; n < 3; ++n)
            {
                char label[16];
                ImFormatString(label, sizeof(label), "row%d", n);
                if (Fluent::Selectable(label, li == n)) li = n;
            }
            Fluent::EndListBox();
        }

        Fluent::BeginNavigationView("nav", 200.0f);
        Fluent::NavPaneTitle("smoke");
        for (int n = 0; n < 3; ++n)
        {
            char label[16];
            ImFormatString(label, sizeof(label), "nav%d", n);
            Fluent::NavItem(label, Fluent::Icon::Home, n == 0);
        }
        Fluent::NavPaneFooter(1);
        Fluent::EndNavigationView();

        if (Fluent::TreeNode("tree"))
        {
            ImGui::TextUnformatted("child");
            Fluent::TreePop();
        }
        Fluent::TreeNodeEx("tree_ex", true);
        Fluent::TreePop();
        Fluent::CollapsingHeader("header");

        if (Fluent::BeginTabBar("tabs"))
        {
            for (int n = 0; n < 2; ++n)
            {
                char label[16];
                ImFormatString(label, sizeof(label), "tab%d", n);
                if (Fluent::BeginTabItem(label))
                {
                    ImGui::TextUnformatted("tab body");
                    Fluent::EndTabItem();
                }
            }
            Fluent::EndTabBar();
        }

        if (Fluent::BeginMenu("menu"))
        {
            Fluent::MenuItem("mi", "Ctrl+M");
            bool sel = false;
            Fluent::MenuItem("mi2", nullptr, &sel);
            Fluent::MenuItem("disabled", nullptr, false, false);
            Fluent::EndMenu();
        }

        if (Fluent::BeginTable("tbl", 2, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg))
        {
            ImGui::TableSetupColumn("A");
            ImGui::TableSetupColumn("B");
            ImGui::TableHeadersRow();
            for (int r = 0; r < 3; ++r)
            {
                ImGui::TableNextRow();
                ImGui::TableSetColumnIndex(0); ImGui::Text("%d", r);
                ImGui::TableSetColumnIndex(1); ImGui::Text("%d", r * 2);
            }
            Fluent::EndTable();
        }

        Fluent::PlotLines("lines", plot, 8);
        Fluent::PlotHistogram("hist", plot, 8);

        if (Fluent::BeginCard("card"))
        {
            Fluent::TextBody("inside a card");
            Fluent::Badge("NEW");
            Fluent::Badge("BETA", Fluent::g_palette.Warning);
        }
        Fluent::EndCard();

        Fluent::Separator();
        Fluent::ProgressBar(progress);
        Fluent::ProgressRing(28.0f);
        Fluent::Tooltip("tip text");

        Fluent::BreadcrumbBar("crumb", crumb_items, IM_COUNTOF(crumb_items));
        Fluent::MultiSelectComboBox("multi", multi_items, IM_COUNTOF(multi_items), multi);
        Fluent::SuggestBox("suggest", suggest, sizeof(suggest), suggest_items,
                           IM_COUNTOF(suggest_items), &suggest_sel, "filter");
        Fluent::KeyBinder("hotkey", &chord);
        Fluent::CalendarPicker("date", &cal_y, &cal_m, &cal_d);
        Fluent::Roller("roller", roller_items, IM_COUNTOF(roller_items), &roller_i);
        Fluent::LCDNumber("lcd", lcd, 8, 1, 40.0f);
        Fluent::LCDNumber("lcd_overflow", -123456789.0, 4, 2, 30.0f);

        Fluent::Button("flow_a");
        Fluent::FlowLayoutNext(80.0f);
        Fluent::Button("flow_b");
        Fluent::FlowLayoutNext(80.0f);
        Fluent::Button("flow_c");

        if (Fluent::BeginToolBar("toolbar", 40.0f))
        {
            Fluent::ToolButton("tb_new", Fluent::Icon::Add);
            Fluent::ToolBarSeparator();
            Fluent::ToolButton("tb_refresh", Fluent::Icon::Refresh, true, true);
        }
        Fluent::EndToolBar();

        if (Fluent::BeginStatusBar("statusbar", 26.0f))
        {
            Fluent::StatusBarText("ready");
            Fluent::StatusBarText("second");
            Fluent::StatusBarTextRight("right");
        }
        Fluent::EndStatusBar();

        if (Fluent::Button("open_dlg"))
            Fluent::OpenDialog("dlg");
        if (Fluent::BeginDialog("dlg", "Delete?"))
        {
            Fluent::TextBody("content");
            Fluent::DialogFooter(Fluent::DialogButtons::YesNoCancel);
        }
        last_result = Fluent::EndDialog();
        if (dlg_open)
            Fluent::CloseDialog("dlg");
        Fluent::MessageDialog("msg", "Notice", "something happened", Fluent::DialogButtons::Ok, &last_result);

        ImGui::End();

        if (frame == 2)
        {
            Fluent::ShowToast("saved", "Ctrl+S", Fluent::ToastVariant::Success, 5.0f);
            Fluent::ShowToast("boom", nullptr, Fluent::ToastVariant::Error, -1.0f); // 常驻
            Fluent::ShowMessageBar("bar", "top center", Fluent::ToastVariant::Info,
                                   Fluent::MessageBarPosition::TopCenter, 5.0f);
            Fluent::ShowMessageBar("bar2", "bottom right", Fluent::ToastVariant::Success,
                                   Fluent::MessageBarPosition::BottomRight, -1.0f);
        }
        Fluent::Toasts().Render(ImVec2(-16.0f, -16.0f));
        Fluent::MessageBars().Render();

        ImGui::Render();
    }

    // 帧真的产出了内容
    const ImDrawData* dd = ImGui::GetDrawData();
    CHECK(dd != nullptr && dd->CmdListsCount > 0);
    int vtx = 0;
    for (int n = 0; n < dd->CmdListsCount; ++n)
        vtx += dd->CmdLists[n]->VtxBuffer.size();
    CHECK(vtx > 1000);

    // 控件跑起来后动画通道确实存在, 并且远低于表的上限(说明回收在起作用)
    const int channels = Fluent::AnimationStateCount();
    CHECK(channels > 0);
    CHECK(channels < AnimationStore::kMaxSlots);

    // 标题栏公布了命中矩形, 且高度按 DPI 走
    CHECK(Fluent::TitleBarHeight() > 0.0f);
    Fluent::TitleBarHits hits;
    CHECK(Fluent::TitleBarGetHits(&hits));
    CHECK(hits.bar_max.x > hits.bar_min.x);
    CHECK(hits.bar_max.y > hits.bar_min.y);
    CHECK(hits.close_max.x > hits.close_min.x);   // 关闭键存在
    CHECK(hits.close_max.x <= hits.bar_max.x);    // 没越出标题栏
    CHECK(hits.min_max.x < hits.max_min.x || hits.min_max.x == hits.max_min.x); // 顺序正确

    // 反复开关对话框不留残渣
    CHECK(!Fluent::IsDialogOpen("never_opened"));

    // 八方向的贴边消息条也跑过了一遍, 队列里还留着常驻那条
    CHECK(Fluent::MessageBars().Count() == 2);
    Fluent::MessageBars().Clear();
}

void TestToastQueue()
{
    HeadlessCtx ctx(true);
    Fluent::ToastManager& tm = Fluent::Toasts();
    tm.Clear();
    CHECK(tm.Count() == 0);

    const ImGuiID a = tm.Show("a", "body", Fluent::ToastVariant::Info, 5.0f);
    const ImGuiID b = tm.Show("b", nullptr, Fluent::ToastVariant::Warning, 5.0f);
    CHECK(a != 0 && b != 0 && a != b);
    CHECK(tm.Count() == 2);

    // 推进时间让到期的那条消失: 每条活 5 秒, c 在第 3 秒出现, 共跑 6 秒
    ImGuiID c = 0;
    for (int n = 0; n < 6 * 60; ++n)
    {
        ImGui::NewFrame();
        if (n == 3 * 60)
            c = tm.Show("c", nullptr, Fluent::ToastVariant::Error, 5.0f);
        tm.Render(ImVec2(-16.0f, -16.0f));
        ImGui::Render();
    }
    CHECK(tm.Count() == 1);                  // 只剩 c
    CHECK(tm.Items[0].id == c);              // 消失的确实是过期的那两条

    // SetMaxVisible 限流: 超出上限的最旧一条要退出, 淡出完才真正离队
    tm.Clear();
    tm.SetMaxVisible(2);
    for (int n = 0; n < 5; ++n)
    {
        ImGui::NewFrame();
        char label[8];
        ImFormatString(label, sizeof(label), "t%d", n);
        tm.Show(label, nullptr, Fluent::ToastVariant::Info, -1.0f); // 常驻
        tm.Render(ImVec2(-16.0f, -16.0f));
        ImGui::Render();
    }
    CHECK(tm.Count() > 2); // 被挤掉的还在淡出, 此刻可以超过上限
    for (int n = 0; n < 60; ++n)
    {
        ImGui::NewFrame();
        tm.Render(ImVec2(-16.0f, -16.0f));
        ImGui::Render();
    }
    CHECK(tm.Count() == 2); // 淡出结束后稳定在上限条数

    // Dismiss(0) 关掉全部
    tm.Dismiss(0);
    for (int n = 0; n < 60; ++n)
    {
        ImGui::NewFrame();
        tm.Render(ImVec2(-16.0f, -16.0f));
        ImGui::Render();
    }
    CHECK(tm.Count() == 0);
    tm.SetMaxVisible(4);
}

// 气泡必须画在应用主窗口之上。踩过的坑: 卡片窗口带 NoBringToFrontOnFocus 时, ImGui 建窗口时把它
// push_front 进 g.Windows, 而 g.Windows 是从后往前画的 —— 队列有内容、顶点也生成了, 屏幕上却
// 一个像素都看不到。只有检查最终 draw data 的顺序才能发现, 光看队列状态是查不出来的。
void TestToastLayering()
{
    HeadlessCtx ctx(true);
    Fluent::ToastManager& tm = Fluent::Toasts();
    tm.Clear();
    tm.Show("置顶", "检查绘制顺序", Fluent::ToastVariant::Info, -1.0f);

    int toast_idx = -1, host_idx = -1, lists = 0;
    for (int n = 0; n < 30; ++n) // 多跑几帧让淡入收敛, 顺便确认顺序不会中途翻回去
    {
        ImGui::NewFrame();
        // 复刻演示程序的主窗口: 铺满视口 + NoBringToFrontOnFocus(停靠宿主的标准写法)
        const ImGuiViewport* vp = ImGui::GetMainViewport();
        ImGui::SetNextWindowPos(vp->WorkPos, ImGuiCond_Always);
        ImGui::SetNextWindowSize(vp->WorkSize, ImGuiCond_Always);
        ImGui::Begin("fluent_host", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoMove |
                                                 ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoBringToFrontOnFocus);
        ImGui::End();
        tm.Render(ImVec2(-16.0f, -16.0f));
        ImGui::Render();

        ImDrawData* dd = ImGui::GetDrawData();
        lists = dd->CmdListsCount;
        toast_idx = host_idx = -1;
        for (int i = 0; i < dd->CmdListsCount; ++i)
        {
            const char* nm = dd->CmdLists[i]->_OwnerName;
            if (!nm)
                continue;
            if (strstr(nm, "fluent_toast_"))
                toast_idx = i;
            else if (strstr(nm, "fluent_host"))
                host_idx = i;
        }
    }
    printf("  draw data: %d 条命令列表, 主窗口 #%d, 气泡 #%d\n", lists, host_idx, toast_idx);
    CHECK(host_idx >= 0);
    CHECK(toast_idx >= 0);
    CHECK(toast_idx > host_idx);
    tm.Clear();
}

void TestDialogFlow()
{
    HeadlessCtx ctx(true);
    int open_frames = 0;

    for (int n = 0; n < 5; ++n)
    {
        ImGui::NewFrame();
        ImGui::Begin("dlg host");
        if (n == 0)
            Fluent::OpenDialog("ask");
        if (Fluent::BeginDialog("ask", "Title"))
        {
            ++open_frames;
            Fluent::TextBody("body");
            Fluent::DialogFooter(Fluent::DialogButtons::OkCancel);
        }
        Fluent::EndDialog();
        ImGui::End();
        ImGui::Render();
        CHECK(Fluent::IsDialogOpen("ask")); // OpenPopup 与 BeginPopupModal 同帧就生效
    }
    CHECK(open_frames == 5); // 模态一旦打开就每帧都在

    // 关闭是"请求", 由本帧的 EndDialog 在弹窗作用域里落地: 所以第一帧仍然可见,
    // 第二帧才消失。Begin 返回 false 时 End 也要能安全调用。
    Fluent::CloseDialog("ask");
    ImGui::NewFrame();
    ImGui::Begin("dlg host");
    const bool still = Fluent::BeginDialog("ask", "Title");
    const Fluent::DialogResult res = Fluent::EndDialog();
    ImGui::End();
    ImGui::Render();
    CHECK(still);
    CHECK(res == Fluent::DialogResult::Close);

    ImGui::NewFrame();
    ImGui::Begin("dlg host");
    const bool visible = Fluent::BeginDialog("ask", "Title");
    Fluent::EndDialog();
    ImGui::End();
    ImGui::Render();
    CHECK(!visible);
    CHECK(!Fluent::IsDialogOpen("ask"));
}

void TestMessageBarQueue()
{
    HeadlessCtx ctx(true);
    Fluent::MessageBarManager& mb = Fluent::MessageBars();
    mb.Clear();
    mb.SetMaxVisible(3);
    CHECK(mb.Count() == 0);

    const ImGuiID a = mb.Show("a", "body", Fluent::ToastVariant::Info,
                              Fluent::MessageBarPosition::TopCenter, 5.0f);
    const ImGuiID b = mb.Show("b", nullptr, Fluent::ToastVariant::Warning,
                              Fluent::MessageBarPosition::BottomRight, 5.0f);
    CHECK(a != 0 && b != 0 && a != b);
    CHECK(mb.Count() == 2);

    // 和 Toast 一样按秒到期: a/b 在 5 秒后关闭, 第 3 秒加入的 c 到第 6 秒还活着
    for (int n = 0; n < 6 * 60; ++n)
    {
        ImGui::NewFrame();
        if (n == 3 * 60)
            mb.Show("c", nullptr, Fluent::ToastVariant::Error,
                    Fluent::MessageBarPosition::CenterLeft, 5.0f);
        mb.Render();
        ImGui::Render();
    }
    CHECK(mb.Count() == 1);
    CHECK(mb.Items[0].variant == Fluent::ToastVariant::Error);

    // 八个位置都能排布(内部按位置分槽堆叠, 越界会写坏相邻槽位)
    mb.Clear();
    mb.SetMaxVisible(8);
    for (int i = 0; i < 8; ++i)
        mb.Show("pos", nullptr, Fluent::ToastVariant::Info, (Fluent::MessageBarPosition)i, -1.0f);
    for (int n = 0; n < 10; ++n)
    {
        ImGui::NewFrame();
        mb.Render();
        ImGui::Render();
    }
    CHECK(mb.Count() == 8);

    // SetMaxVisible 限流 + Dismiss(0)
    mb.SetMaxVisible(2);
    mb.Show("extra", nullptr, Fluent::ToastVariant::Info,
            Fluent::MessageBarPosition::TopLeft, -1.0f);
    for (int n = 0; n < 60; ++n)
    {
        ImGui::NewFrame();
        mb.Render();
        ImGui::Render();
    }
    CHECK(mb.Count() == 2);
    mb.Dismiss(0);
    for (int n = 0; n < 60; ++n)
    {
        ImGui::NewFrame();
        mb.Render();
        ImGui::Render();
    }
    CHECK(mb.Count() == 0);
    mb.SetMaxVisible(3);
}

// 与 Toast 相同的层级要求: 消息条必须排在宿主窗口之后的 draw data 里。
void TestMessageBarLayering()
{
    HeadlessCtx ctx(true);
    Fluent::MessageBarManager& mb = Fluent::MessageBars();
    mb.Clear();
    mb.Show("top", "check order", Fluent::ToastVariant::Info,
            Fluent::MessageBarPosition::TopCenter, -1.0f);

    int bar_idx = -1, host_idx = -1;
    for (int n = 0; n < 30; ++n)
    {
        ImGui::NewFrame();
        const ImGuiViewport* vp = ImGui::GetMainViewport();
        ImGui::SetNextWindowPos(vp->WorkPos, ImGuiCond_Always);
        ImGui::SetNextWindowSize(vp->WorkSize, ImGuiCond_Always);
        ImGui::Begin("msgbar_host", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoMove |
                                                ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoBringToFrontOnFocus);
        ImGui::End();
        mb.Render();
        ImGui::Render();

        ImDrawData* dd = ImGui::GetDrawData();
        bar_idx = host_idx = -1;
        for (int i = 0; i < dd->CmdListsCount; ++i)
        {
            const char* nm = dd->CmdLists[i]->_OwnerName;
            if (!nm)
                continue;
            if (strstr(nm, "fluent_msgbar_"))
                bar_idx = i;
            else if (strstr(nm, "msgbar_host"))
                host_idx = i;
        }
    }
    printf("  draw data: host #%d, message bar #%d\n", host_idx, bar_idx);
    CHECK(host_idx >= 0);
    CHECK(bar_idx >= 0);
    CHECK(bar_idx > host_idx);
    mb.Clear();
}

} // namespace

// ============================================================== 编辑对齐 ====
// Drag 未编辑时数值居中, 双击进入编辑后文字顶点仍应落在控件水平中心;
// ColorEdit 内部的 R/G/B/A 分量同理。

struct GlyphBounds
{
    bool  any    = false;
    float min_x  = 0.0f, max_x  = 0.0f;
    float min_y  = 0.0f, max_y  = 0.0f;
};

static GlyphBounds GlyphsInside(const ImRect& rect)
{
    GlyphBounds b;
    const ImDrawData* dd = ImGui::GetDrawData();
    if (dd == nullptr)
        return b;
    // 只取正文颜色的顶点: 背景是白像素 UV, 圆角/边框的抗锯齿边用图集里的线条 UV 且颜色不同
    const ImU32 text_col = ImGui::GetColorU32(ImGuiCol_Text);
    for (int li = 0; li < dd->CmdListsCount; ++li)
    {
        const ImDrawList* dl = dd->CmdLists[li];
        for (int vi = 0; vi < dl->VtxBuffer.Size; ++vi)
        {
            const ImDrawVert& v = dl->VtxBuffer[vi];
            if (v.col != text_col)
                continue;
            if (v.pos.x < rect.Min.x - 1.0f || v.pos.x > rect.Max.x + 1.0f ||
                v.pos.y < rect.Min.y - 1.0f || v.pos.y > rect.Max.y + 1.0f)
                continue;
            if (!b.any)
            {
                b.any = true;
                b.min_x = b.max_x = v.pos.x;
                b.min_y = b.max_y = v.pos.y;
            }
            b.min_x = ImMin(b.min_x, v.pos.x);
            b.max_x = ImMax(b.max_x, v.pos.x);
            b.min_y = ImMin(b.min_y, v.pos.y);
            b.max_y = ImMax(b.max_y, v.pos.y);
        }
    }
    return b;
}

void TestDragEditKeepsCenter()
{
    HeadlessCtx ctx(true);
    float value = 12.5f;
    ImRect field;
    GlyphBounds idle, editing;
    bool editing_seen = false;

    for (int frame = 0; frame < 14; ++frame)
    {
        ImGuiIO& io = ImGui::GetIO();
        if (frame == 0)
            io.AddMousePosEvent(900.0f, 600.0f);
        else
            io.AddMousePosEvent((field.Min.x + field.Max.x) * 0.5f, (field.Min.y + field.Max.y) * 0.5f);
        // 第一次按下/抬起只是单击; 第二次按下构成双击, 把 Drag 变成文本编辑
        if (frame == 3) io.AddMouseButtonEvent(0, true);
        if (frame == 4) io.AddMouseButtonEvent(0, false);
        if (frame == 6) io.AddMouseButtonEvent(0, true);
        if (frame == 8) io.AddMouseButtonEvent(0, false);

        ImGui::NewFrame();
        ImGui::SetNextWindowPos(ImVec2(40.0f, 40.0f));
        ImGui::SetNextWindowSize(ImVec2(520.0f, 240.0f));
        ImGui::Begin("align_drag", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
                                           ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoScrollbar);
        ImGui::PushItemWidth(300.0f);
        Fluent::DragFloat("偏移", &value, 1.0f, 0.0f, 100.0f, "%.1f");
        ImGui::PopItemWidth();
        if (frame == 0)
            field = ImRect(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
        ImGui::End();
        ImGui::Render();

        if (frame == 2)
            idle = GlyphsInside(field);
        if (frame >= 9)
        {
            editing = GlyphsInside(field);
            editing_seen |= io.WantTextInput;
        }
    }

    CHECK(idle.any);
    CHECK(editing.any);
    CHECK(editing_seen);
    const float field_center = (field.Min.x + field.Max.x) * 0.5f;
    CHECK_NEAR((idle.min_x + idle.max_x) * 0.5f, field_center, 2.0f);
    CHECK_NEAR((editing.min_x + editing.max_x) * 0.5f, field_center, 2.0f);
}

// 按住拖动/上下拖动都不能改值, 只有双击进入文本编辑后输入才生效。
void TestDragOnlyChangesInTextEdit()
{
    HeadlessCtx ctx(true);
    float value = 12.5f;
    ImRect field;
    bool drag_active = false, edit_active = false;

    for (int frame = 0; frame < 42; ++frame)
    {
        ImGuiIO& io = ImGui::GetIO();
        const ImVec2 center = field.GetCenter();
        if (frame == 0)
            io.AddMousePosEvent(900.0f, 600.0f);
        else if (frame == 5)
            io.AddMousePosEvent(center.x + 90.0f, center.y + 60.0f);
        else if (frame == 6)
            io.AddMousePosEvent(center.x + 180.0f, center.y - 50.0f);
        else
            io.AddMousePosEvent(center.x, center.y);
        // 先按住拖动; 超过双击间隔后, 再双击进入文本编辑并输入 7
        if (frame == 3)  io.AddMouseButtonEvent(0, true);
        if (frame == 8)  io.AddMouseButtonEvent(0, false);
        if (frame == 30) io.AddMouseButtonEvent(0, true);
        if (frame == 31) io.AddMouseButtonEvent(0, false);
        if (frame == 33) io.AddMouseButtonEvent(0, true);
        if (frame == 34) io.AddMouseButtonEvent(0, false);
        if (frame == 36) io.AddInputCharacter('7');
        if (frame == 37) io.AddKeyEvent(ImGuiKey_Enter, true);
        if (frame == 38) io.AddKeyEvent(ImGuiKey_Enter, false);

        ImGui::NewFrame();
        ImGui::SetNextWindowPos(ImVec2(40.0f, 40.0f));
        ImGui::SetNextWindowSize(ImVec2(520.0f, 240.0f));
        ImGui::Begin("drag_edit_only", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
                                                  ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoScrollbar);
        ImGui::PushItemWidth(300.0f);
        Fluent::DragFloat("偏移", &value, 1.0f, 0.0f, 100.0f, "%.1f");
        ImGui::PopItemWidth();
        if (frame == 0)
            field = ImRect(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
        if (frame >= 3 && frame <= 8)
            drag_active |= ImGui::IsItemActive();
        if (frame >= 33)
            edit_active |= io.WantTextInput;
        ImGui::End();
        ImGui::Render();

        if (frame >= 4 && frame <= 9)
            CHECK_NEAR(value, 12.5f, 0.0001f); // 拖动全程不动值
        if (frame == 35)
            CHECK_NEAR(value, 12.5f, 0.0001f); // 刚进入编辑、尚未输入
    }

    CHECK(drag_active);
    CHECK(edit_active);
    CHECK_NEAR(value, 7.0f, 0.0001f);
}

void TestColorEditComponentKeepsCenter()
{
    HeadlessCtx ctx(true);
    float col[3] = { 0.8f, 0.9f, 0.6f }; // 三个分量都是三位数, 静止与编辑文本等宽
    ImRect field, comp;
    GlyphBounds idle, editing;
    bool editing_seen = false;

    for (int frame = 0; frame < 14; ++frame)
    {
        ImGuiIO& io = ImGui::GetIO();
        if (frame == 0)
            io.AddMousePosEvent(900.0f, 600.0f);
        else if (comp.GetWidth() > 0.0f)
            io.AddMousePosEvent(comp.GetCenter().x, comp.GetCenter().y);
        if (frame == 3) io.AddMouseButtonEvent(0, true);
        if (frame == 4) io.AddMouseButtonEvent(0, false);
        if (frame == 6) io.AddMouseButtonEvent(0, true);
        if (frame == 8) io.AddMouseButtonEvent(0, false);

        ImGui::NewFrame();
        ImGui::SetNextWindowPos(ImVec2(40.0f, 40.0f));
        ImGui::SetNextWindowSize(ImVec2(560.0f, 260.0f));
        ImGui::Begin("align_color", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
                                            ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoScrollbar);
        ImGui::PushItemWidth(320.0f);
        Fluent::ColorEdit3("强调色", col);
        ImGui::PopItemWidth();
        if (frame == 0)
        {
            // ColorEdit 的 item 矩形 = 三个分量 + 右侧色块; 按原生布局取第二个分量
            field = ImRect(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
            const float spacing = ImGui::GetStyle().ItemInnerSpacing.x;
            const float w_items = field.GetWidth() - (field.GetHeight() + spacing) - spacing * 2.0f;
            const float x0 = field.Min.x + IM_TRUNC(w_items / 3.0f) + spacing;
            const float x1 = field.Min.x + IM_TRUNC(w_items * 2.0f / 3.0f) + spacing;
            comp = ImRect(ImVec2(x0, field.Min.y), ImVec2(x1, field.Max.y));
        }
        ImGui::End();
        ImGui::Render();

        if (frame == 2)
            idle = GlyphsInside(comp);
        if (frame >= 9)
        {
            editing = GlyphsInside(comp);
            editing_seen |= io.WantTextInput;
        }
    }

    CHECK(comp.GetWidth() > 20.0f);
    CHECK(idle.any);
    CHECK(editing.any);
    CHECK(editing_seen);
    const float comp_center = comp.GetCenter().x;
    CHECK_NEAR((idle.min_x + idle.max_x) * 0.5f, comp_center, 2.5f);
    CHECK_NEAR((editing.min_x + editing.max_x) * 0.5f, comp_center, 2.5f);
}

// 滚轮不能在一帧里整格瞬移: 目标值一次加满, 当前偏移逐帧逼近, 同时保持单调。
void TestSmoothScrollAnimatesWheel()
{
    HeadlessCtx ctx(true);
    float step = 0.0f, first = -1.0f, prev = -1.0f, settled = 0.0f;
    bool monotonic = true;

    for (int frame = 0; frame < 50; ++frame)
    {
        ImGuiIO& io = ImGui::GetIO();
        io.AddMousePosEvent(160.0f, 120.0f); // 落在内容子窗口里
        if (frame == 2)
            io.AddMouseWheelEvent(0.0f, -1.0f); // 向下滚一格

        ImGui::NewFrame();
        ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f));
        ImGui::SetNextWindowSize(ImVec2(600.0f, 400.0f));
        ImGui::Begin("smooth_scroll_host", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
                                                  ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoScrollbar);
        ImGui::BeginChild("smooth_area", ImVec2(320.0f, 220.0f), 0, ImGuiWindowFlags_NoScrollWithMouse);
        Fluent::SmoothScrollY();
        if (frame == 0)
            step = ImTrunc(ImMin(5.0f * ImGui::GetFontSize(), ImGui::GetWindowHeight() * 0.67f));
        ImGui::Dummy(ImVec2(80.0f, 2000.0f)); // 撑出滚动范围
        const float scroll = ImGui::GetScrollY();
        ImGui::EndChild();
        ImGui::End();
        ImGui::Render();

        if (frame == 3)
            first = scroll; // 滚轮之后的首个生效帧
        if (frame >= 3 && frame < 40)
        {
            if (scroll + 0.01f < prev)
                monotonic = false;
            prev = scroll;
        }
        settled = scroll;
    }

    CHECK(step > 10.0f);
    CHECK(first > 0.0f);
    CHECK(first < step * 0.6f); // 只走了第一小段, 不是整格
    CHECK(monotonic);
    CHECK_NEAR(settled, step, 1.0f);
}

// ============================================================ 回归测试 ====

void TestWrapTextLines()
{
    HeadlessCtx ctx(true);
    ImGui::NewFrame();
    ImGui::Begin("wrap_test");

    const char* st[16] = {};
    using Fluent::Detail::WrapTextLines;

    CHECK(WrapTextLines(nullptr, 200.0f, st, 16) == 0);
    CHECK(WrapTextLines("", 200.0f, st, 16) == 0);

    // 空行 / 行首换行以前会卡死在同一个字节上
    int n = WrapTextLines("a\n\nb", 200.0f, st, 16);
    CHECK(n == 3);
    CHECK(st[0] == nullptr ? false : st[0][0] == 'a');
    CHECK(st[1] == nullptr ? false : st[1][0] == '\n');
    CHECK(st[2] == nullptr ? false : st[2][0] == 'b');

    n = WrapTextLines("\n", 200.0f, st, 16);
    CHECK(n == 1);
    n = WrapTextLines("a\n\n\nb", 200.0f, st, 16);
    CHECK(n == 4);
    n = WrapTextLines("line1\nline2", 200.0f, st, 16);
    CHECK(n == 2);
    CHECK(st[1] == nullptr ? false : st[1][0] == 'l');

    // 长英文句子必须按词换行, 而不是整行塞进一张卡片
    const char* ascii = "The quick brown fox jumps over the lazy dog again and again and again";
    n = WrapTextLines(ascii, 120.0f, st, 16);
    CHECK(n > 1);
    for (int i = 0; i < n && i < 16; ++i)
        CHECK(st[i] >= ascii && st[i] <= ascii + strlen(ascii));

    // 没有空格的长词按码点强断, 不能整词溢出
    const char* word = "supercalifragilisticexpialidocious";
    n = WrapTextLines(word, 30.0f, st, 16);
    CHECK(n > 1);
    for (int i = 0; i < n && i < 16; ++i)
        CHECK(st[i] >= word && st[i] <= word + strlen(word));

    // max_out 只限制写入, 返回值仍是总行数(调用方按它算卡片高度)
    const char* many = "1\n2\n3\n4\n5\n6";
    const char* small[2] = {};
    n = WrapTextLines(many, 200.0f, small, 2);
    CHECK(n == 6);
    CHECK(small[0] == many);
    CHECK(small[1] != nullptr && small[1][0] == '2');

    // 被字节截断的 UTF-8(尾部只剩半个字符)不能越界读
    char trunc[] = { 'a', 'b', (char)0xE4, (char)0xB8, '\0' };
    n = WrapTextLines(trunc, 200.0f, st, 16);
    CHECK(n == 1);

    char fix[] = { 'a', 'b', (char)0xE4, (char)0xB8, '\0' };
    Fluent::Detail::Utf8Truncate(fix);
    CHECK(strcmp(fix, "ab") == 0);
    char valid[] = "\xE4\xB8\xAD\xE6\x96\x87";
    Fluent::Detail::Utf8Truncate(valid);
    CHECK(strcmp(valid, "\xE4\xB8\xAD\xE6\x96\x87") == 0);

    ImGui::End();
    ImGui::EndFrame();

    // 通过公开 API 走一遍: 空标题 + 连续空行 + 超长中文标题(按字符边界截断)都不得崩
    Fluent::Toasts().Clear();
    Fluent::ShowToast("", "第一行\n\n第二行");
    char long_cn[43 * 3 + 1] = {};
    for (int i = 0; i < 43; ++i)
        memcpy(long_cn + i * 3, "\xE4\xB8\xAD", 3);
    Fluent::ShowToast(long_cn, "body");
    CHECK(Fluent::Toasts().Count() == 2);
    CHECK(strlen(Fluent::Toasts().Items[1].title) == 42 * 3); // 43 个汉字超 127 字节容量, 丢掉最后一个完整字
    for (int frame = 0; frame < 3; ++frame)
    {
        ImGui::NewFrame();
        ImGui::Begin("toast_host");
        ImGui::End();
        Fluent::Toasts().Render();
        ImGui::Render();
    }
    Fluent::Toasts().Clear();
}

void TestTabsStyleBalance()
{
    HeadlessCtx ctx(true);
    ImGui::NewFrame();
    ImGui::Begin("tabs_style");
    ImGuiContext& g = *ImGui::GetCurrentContext();
    const int before = g.StyleVarStack.Size;
    g.CurrentWindow->SkipItems = true;
    const bool skipped = Fluent::BeginTabBar("tb_skip");
    g.CurrentWindow->SkipItems = false;
    CHECK(!skipped);
    CHECK(g.StyleVarStack.Size == before); // 返回 false 时三个 PushStyleVar 必须弹掉
    ImGui::End();
    ImGui::EndFrame();

    ImGui::NewFrame();
    ImGui::Begin("tabs_style_ok");
    const int before2 = g.StyleVarStack.Size;
    if (Fluent::BeginTabBar("tb_ok"))
    {
        if (Fluent::BeginTabItem("a"))
            Fluent::EndTabItem();
        Fluent::EndTabBar();
    }
    CHECK(g.StyleVarStack.Size == before2);
    ImGui::End();
    ImGui::EndFrame();
}

void TestPreLabelHidesHash()
{
    HeadlessCtx ctx(true);
    ImGui::NewFrame();
    ImGui::Begin("prelabel_test");
    Fluent::Detail::PreLabel("Visible##hidden");
    const float rendered = ImGui::GetItemRectSize().x;
    const float visible = ImGui::CalcTextSize("Visible").x;
    const float full = ImGui::CalcTextSize("Visible##hidden").x;
    CHECK(full > visible + 1.0f);
    CHECK_NEAR(rendered, visible, 1.0f);

    // 只有隐藏 ID 的标签("##foo")不应提交任何文本项, 也不能占一行高度
    const float cursor_y = ImGui::GetCursorPosY();
    Fluent::Detail::PreLabel("##only_id");
    CHECK(ImGui::GetCursorPosY() == cursor_y);
    ImGui::End();
    ImGui::EndFrame();
}

void TestFontLoading()
{
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.DisplaySize = ImVec2(1280.0f, 720.0f);
    io.DeltaTime = 1.0f / 60.0f;
    io.IniFilename = nullptr;

    const char* probes[] = {
        "C:/Windows/Fonts/segoeui.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
        "/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc",
        "/System/Library/Fonts/SFNS.ttf",
    };
    bool has_system_font = false;
    for (const char* path : probes)
    {
        if (FILE* f = fopen(path, "rb")) { fclose(f); has_system_font = true; break; }
    }
    const char* icon_probes[] = {
        "C:/Windows/Fonts/SegoeIcons.ttf",
        "C:/Windows/Fonts/segmdl2.ttf",
        "/usr/share/fonts/WindowsFonts/SegoeIcons.ttf",
        "/usr/share/fonts/WindowsFonts/segmdl2.ttf",
    };
    bool has_icon_font = false;
    for (const char* path : icon_probes)
    {
        if (FILE* f = fopen(path, "rb")) { fclose(f); has_icon_font = true; break; }
    }

    Fluent::FontConfig cfg;
    cfg.base_size = 15.0f;
    cfg.with_cjk = true;
    const bool ok = Fluent::LoadFonts(cfg);
    if (has_system_font)
        CHECK(ok); // 有候选字体的机器(CI 的 Windows / Ubuntu)自动探测必须能成功
    CHECK(ImGui::GetStyle().FontSizeBase == 15.0f);
    if (ok)
        CHECK(io.FontDefault != nullptr);
    if (has_icon_font)
        CHECK(Fluent::GetIconFont() != nullptr); // 安装了图标字体时自动探测必须找到它

    // 显式路径写错时退回自动探测, 不能 assert/崩溃
    Fluent::FontConfig bad;
    bad.text = "Z:/definitely/not/here.ttf";
    bad.text_bold = bad.cjk = bad.icons = bad.text;
    bad.base_size = 14.0f;
    const bool ok2 = Fluent::LoadFonts(bad);
    if (has_system_font)
        CHECK(ok2);
    CHECK(ImGui::GetStyle().FontSizeBase == 14.0f);

    if (io.Fonts->Fonts.empty())
        io.Fonts->AddFontDefault();
    io.Fonts->Build();
    ImGui::NewFrame();
    ImGui::Begin("font_host");
    ImGui::TextUnformatted("字体测试");
    ImGui::End();
    ImGui::Render();
    ImGui::DestroyContext();
}

void TestStyleSyncFromPalette()
{
    HeadlessCtx ctx(true);
    Fluent::ApplyTheme(true);
    const ImVec4 custom(0.2f, 0.4f, 0.6f, 1.0f);
    const ImVec4 text(0.9f, 0.1f, 0.1f, 1.0f);
    Fluent::g_palette.Accent = custom;
    Fluent::g_palette.TextPrimary = text;
    Fluent::SyncStyleFromPalette();
    const ImGuiStyle& st = ImGui::GetStyle();
    CHECK(st.Colors[ImGuiCol_SliderGrab] == custom);
    CHECK(st.Colors[ImGuiCol_Text] == text);
    CHECK(st.Colors[ImGuiCol_WindowBg].x < 0.2f); // 仍是深色主题
    Fluent::ApplyTheme(false);
}

void TestSeparatorGeometry()
{
    HeadlessCtx ctx(true);
    ImGui::NewFrame();
    ImGui::Begin("sep_test");
    Fluent::Separator();
    const ImVec2 a = ImGui::GetItemRectMin();
    const ImVec2 b = ImGui::GetItemRectMax();
    CHECK(b.x > a.x + 1.0f);
    CHECK(b.y > a.y);
    ImGui::End();
    ImGui::EndFrame();
}

void TestSliderIntPrecision()
{
    HeadlessCtx ctx(true);
    int big = 16777217; // float 无法精确表示, 旧实现会在此帧悄悄改成 16777216 并返回 true
    bool changed = false;
    ImGui::NewFrame();
    ImGui::Begin("slider_int");
    ImGui::PushItemWidth(200.0f);
    changed = Fluent::SliderInt("big", &big, 0, 100000000);
    ImGui::PopItemWidth();
    ImGui::End();
    ImGui::EndFrame();
    CHECK(big == 16777217);
    CHECK(!changed);

    int imax = INT_MAX;
    ImGui::NewFrame();
    ImGui::Begin("slider_int_max");
    ImGui::PushItemWidth(200.0f);
    Fluent::SliderInt("imax", &imax, 0, INT_MAX);
    ImGui::PopItemWidth();
    ImGui::End();
    ImGui::EndFrame();
    CHECK(imax == INT_MAX);
}

void TestNumberBoxBlurCommits()
{
    HeadlessCtx ctx(true);
    float value = 1.5f;
    ImRect field;
    for (int frame = 0; frame < 16; ++frame)
    {
        ImGuiIO& io = ImGui::GetIO();
        if (frame == 0)
            io.AddMousePosEvent(900.0f, 600.0f);
        else if (frame >= 1 && frame <= 3)
            io.AddMousePosEvent(field.GetCenter().x, field.GetCenter().y);
        else if (frame == 7)
            io.AddMousePosEvent(900.0f, 600.0f);
        if (frame == 2) io.AddMouseButtonEvent(0, true);
        if (frame == 3) io.AddMouseButtonEvent(0, false);
        if (frame == 4)
        {
            io.AddKeyEvent(ImGuiKey_LeftCtrl, true);
            io.AddKeyEvent(ImGuiKey_A, true);
        }
        if (frame == 5)
        {
            io.AddKeyEvent(ImGuiKey_A, false);
            io.AddKeyEvent(ImGuiKey_LeftCtrl, false);
            io.AddInputCharacter('7');
        }
        if (frame == 8) io.AddMouseButtonEvent(0, true);
        if (frame == 9) io.AddMouseButtonEvent(0, false);

        ImGui::NewFrame();
        ImGui::SetNextWindowPos(ImVec2(40.0f, 40.0f));
        ImGui::SetNextWindowSize(ImVec2(520.0f, 240.0f));
        ImGui::Begin("numbox_blur", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
                                                ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoScrollbar);
        ImGui::PushItemWidth(240.0f);
        if (frame == 0)
        {
            const ImVec2 cur = ImGui::GetCursorScreenPos();
            const float line_h = ImGui::GetTextLineHeight();
            const float spacing_y = ImGui::GetStyle().ItemSpacing.y;
            const float font_h = ImGui::GetFontSize();
            const float pad_y = ImMax(4.0f, (Fluent::Detail::Sc(Fluent::g_metrics.ControlHeight) - font_h) * 0.5f);
            const float field_h = font_h + pad_y * 2.0f;
            field = ImRect(ImVec2(cur.x, cur.y + line_h + spacing_y),
                           ImVec2(cur.x + 180.0f, cur.y + line_h + spacing_y + field_h));
        }
        Fluent::NumberFloat("偏移", &value, 1.0f, 0.0f, 100.0f, "%.1f");
        ImGui::PopItemWidth();
        ImGui::End();
        ImGui::Render();
    }
    CHECK_NEAR(value, 7.0f, 0.0001f); // 没按回车, 点别处也必须提交
}

void TestSliderCtrlClickEdit()
{
    HeadlessCtx ctx(true);
    float value = 1.5f;
    ImRect track;
    for (int frame = 0; frame < 14; ++frame)
    {
        ImGuiIO& io = ImGui::GetIO();
        if (frame == 0)
            io.AddMousePosEvent(900.0f, 600.0f);
        else if (frame == 1)
            io.AddMousePosEvent(track.GetCenter().x, track.GetCenter().y);
        if (frame == 2)
        {
            io.AddKeyEvent(ImGuiMod_Ctrl, true);
            io.AddMouseButtonEvent(0, true);
        }
        if (frame == 3)
        {
            io.AddMouseButtonEvent(0, false);
            io.AddKeyEvent(ImGuiMod_Ctrl, false);
        }
        if (frame == 4) { io.AddKeyEvent(ImGuiMod_Ctrl, true); io.AddKeyEvent(ImGuiKey_A, true); }
        if (frame == 5)
        {
            io.AddKeyEvent(ImGuiKey_A, false);
            io.AddKeyEvent(ImGuiMod_Ctrl, false);
            io.AddInputCharacter('7');
        }
        if (frame == 6) io.AddKeyEvent(ImGuiKey_Enter, true);
        if (frame == 7) io.AddKeyEvent(ImGuiKey_Enter, false);

        ImGui::NewFrame();
        ImGui::SetNextWindowPos(ImVec2(40.0f, 40.0f));
        ImGui::SetNextWindowSize(ImVec2(520.0f, 240.0f));
        ImGui::Begin("slider_edit", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
                                             ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoScrollbar);
        ImGui::PushItemWidth(240.0f);
        Fluent::SliderFloat("数值", &value, 0.0f, 100.0f, "%.1f");
        if (frame == 0)
            track = ImRect(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
        ImGui::PopItemWidth();
        ImGui::End();
        ImGui::Render();
    }
    CHECK_NEAR(value, 7.0f, 0.0001f);
}

void TestKeyboardActivation()
{
    HeadlessCtx ctx(true);
    bool check = false;
    for (int frame = 0; frame < 4; ++frame)
    {
        ImGui::NewFrame();
        ImGui::Begin("nav_act");
        if (frame == 0)
            ImGui::ActivateItemByID(ImGui::GetID("chk_nav"));
        Fluent::CheckBox("chk_nav", &check);
        ImGui::End();
        ImGui::Render();
    }
    CHECK(check);

    bool clicked = false;
    for (int frame = 0; frame < 4; ++frame)
    {
        ImGui::NewFrame();
        ImGui::Begin("nav_btn");
        if (frame == 0)
            ImGui::ActivateItemByID(ImGui::GetID("btn_nav"));
        if (Fluent::Button("btn_nav"))
            clicked = true;
        ImGui::End();
        ImGui::Render();
    }
    CHECK(clicked);
}

void TestDialogStaleClose()
{
    HeadlessCtx ctx(true);
    Fluent::CloseDialog("ghost"); // 未打开时的关闭请求不能留到以后生效
    Fluent::OpenDialog("ghost");
    Fluent::DialogResult last = Fluent::DialogResult::None;
    bool visible = false;
    for (int n = 0; n < 3; ++n)
    {
        ImGui::NewFrame();
        ImGui::Begin("dlg_stale_host");
        if (Fluent::BeginDialog("ghost", "Title"))
            visible = true;
        last = Fluent::EndDialog();
        ImGui::End();
        ImGui::Render();
    }
    CHECK(visible);
    CHECK(last == Fluent::DialogResult::None);
    CHECK(Fluent::IsDialogOpen("ghost"));

    Fluent::CloseDialog("ghost");
    ImGui::NewFrame();
    ImGui::Begin("dlg_stale_host");
    Fluent::BeginDialog("ghost", "Title");
    last = Fluent::EndDialog();
    ImGui::End();
    ImGui::Render();
    CHECK(last == Fluent::DialogResult::Close);
}

void TestDialogInputEnterGuard()
{
    HeadlessCtx ctx(true);
    char buf[32] = "abc";
    ImRect input_rect;
    bool visible_all = true, closed_early = false;
    for (int frame = 0; frame < 12; ++frame)
    {
        ImGuiIO& io = ImGui::GetIO();
        if (frame == 0)
            io.AddMousePosEvent(900.0f, 600.0f);
        else
            io.AddMousePosEvent(input_rect.GetCenter().x, input_rect.GetCenter().y);
        if (frame == 2) io.AddMouseButtonEvent(0, true);
        if (frame == 3) io.AddMouseButtonEvent(0, false);
        if (frame == 4) io.AddInputCharacter('x');
        if (frame == 5) io.AddKeyEvent(ImGuiKey_Enter, true);
        if (frame == 6) io.AddKeyEvent(ImGuiKey_Enter, false);

        ImGui::NewFrame();
        ImGui::Begin("dlg_input_host");
        if (frame == 0)
            Fluent::OpenDialog("dlg_input");
        bool visible = false;
        if (Fluent::BeginDialog("dlg_input", "Title"))
        {
            visible = true;
            ImGui::PushItemWidth(180.0f);
            Fluent::InputText("名字", buf, sizeof(buf));
            input_rect = ImRect(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
            ImGui::PopItemWidth();
        }
        const Fluent::DialogResult res = Fluent::EndDialog();
        ImGui::End();
        ImGui::Render();
        visible_all &= visible;
        if (res != Fluent::DialogResult::None)
            closed_early = true;
    }
    CHECK(input_rect.GetWidth() > 20.0f);
    CHECK(visible_all);
    CHECK(!closed_early); // 输入框里回车只提交文本, 不应把对话框按默认按钮关掉
    CHECK(strcmp(buf, "abcx") == 0);
    CHECK(Fluent::IsDialogOpen("dlg_input"));
    Fluent::CloseDialog("dlg_input");
}

// ==================================================================== 入口 ====

int main(int, char**)
{
    setvbuf(stdout, nullptr, _IONBF, 0); // 崩溃时也要看得见跑到哪一步
    printf("== fluent tests ==\n");
    Run("theme tokens",            TestThemeTokens);
    Run("theme -> ImGuiStyle",     TestThemeStyleWiring);
    Run("color/id helpers",        TestThemeMixHelpers);
    Run("settings in memory",      TestSettingsMemory);
    Run("settings json",           TestSettingsJson);
    Run("settings rejects junk",   TestSettingsRejectsBadJson);
    Run("settings on disk",        TestSettingsDisk);
    Run("animation store",         TestAnimationStore);
    Run("animation public api",    TestAnimationPublicApi);
    Run("all widgets smoke",       TestAllWidgetsSmoke);
    Run("drag edit alignment",     TestDragEditKeepsCenter);
    Run("drag only edits in text", TestDragOnlyChangesInTextEdit);
    Run("color edit alignment",    TestColorEditComponentKeepsCenter);
    Run("smooth wheel scrolling",  TestSmoothScrollAnimatesWheel);
    Run("wrap text lines",         TestWrapTextLines);
    Run("tabs style balance",      TestTabsStyleBalance);
    Run("prelabel hides ##",       TestPreLabelHidesHash);
    Run("font config / discovery", TestFontLoading);
    Run("style sync from palette", TestStyleSyncFromPalette);
    Run("separator geometry",      TestSeparatorGeometry);
    Run("slider int precision",    TestSliderIntPrecision);
    Run("numberbox blur commits",  TestNumberBoxBlurCommits);
    Run("slider ctrl+click edit",  TestSliderCtrlClickEdit);
    Run("keyboard activation",     TestKeyboardActivation);
    Run("dialog stale close",      TestDialogStaleClose);
    Run("dialog input enter guard", TestDialogInputEnterGuard);
    Run("toast queue",             TestToastQueue);
    Run("toast layering",          TestToastLayering);
    Run("message bar queue",       TestMessageBarQueue);
    Run("message bar layering",    TestMessageBarLayering);
    Run("dialog flow",             TestDialogFlow);

    printf("%d checks, %d failed\n", g_checks, g_fails);
    if (g_fails == 0)
        printf("fluent tests passed\n");
    return g_fails == 0 ? 0 : 1;
}
