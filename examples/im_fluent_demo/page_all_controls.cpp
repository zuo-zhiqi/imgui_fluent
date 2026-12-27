// examples/im_fluent_demo/page_all_controls.cpp - 导航页: 全部控件总览
//
// 这一页按类别把库里所有控件各摆至少一次, 并覆盖主要变体/状态:
// 文字、按钮、选择、文本输入、数值、颜色、组合框与高级输入、列表/树、
// 表格/选项卡/图表/LCD、工具栏/面包屑/状态栏/流式布局、菜单/弹层/提示、
// 进度与反馈(Toast/MessageBar/ContentDialog)。页面较长, 用滚轮查看。
#include "demo.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

namespace {

const char* const kAllThemes[]    = { "跟随系统", "浅色", "深色", "高对比度" };
const char* const kAllLanguages[] = { "C++", "Rust", "Python", "C#" };
const char* const kAllListItems[] = { "主页", "收件箱", "日历", "联系人", "设置", "回收站" };
const char* const kAllSearchItems[] = { "fluent", "imgui", "FLTK", "WinUI 3", "Qt Widgets", "DirectX 11" };
const char* const kAllQuality[]   = { "草稿", "标准", "高", "极致" };
const char* const kAllCrumbs[]    = { "全部控件", "输入", "数值" };
const char* const kAllTags[]      = { "C++17", "Dear ImGui 1.93", "WinUI 3", "Fluent Design",
                                      "SDL2", "OpenGL 3", "DirectX 11", "CMake", "DPI-aware" };
const char* const kAllBarTitles[] = { "左上", "上中", "右上", "左中", "右中", "左下", "下中", "右下" };

float AllButtonWidth(const char* text)
{
    const float scale = ImGui::GetFontSize() / 16.0f;
    return ImGui::CalcTextSize(text).x + (Fluent::g_metrics.ButtonPadX * 2.0f + 2.0f) * scale;
}

// ------------------------------------------------------------ 文字 ----

void DrawAllTextCard()
{
    if (Fluent::BeginCard("all_text"))
    {
        Fluent::TextSubtitle("文字 Text — Type Ramp");
        Fluent::TextDisplay("Display");
        Fluent::TextTitle("Title");
        Fluent::TextSubtitle("Subtitle");
        Fluent::TextBody("Body — 正文的默认层级。");
        Fluent::Text(Fluent::TextVariant::BodyStrong, "BodyStrong 通过 Text(variant, ...) 输出");
        Fluent::TextCaption("Caption — 辅助说明文字。");
        Fluent::ColoredText(Fluent::TextVariant::Body, Fluent::g_palette.Success, "ColoredText: 成功色");
        Fluent::ColoredText(Fluent::TextVariant::Body, Fluent::g_palette.Warning, "ColoredText: 警告色");
        Fluent::ColoredText(Fluent::TextVariant::Body, Fluent::g_palette.Error, "ColoredText: 错误色");
        Fluent::PushText(Fluent::TextVariant::Subtitle);
        Fluent::TextBody("PushText / PopText 包裹的整段文字");
        Fluent::PopText();
    }
    Fluent::EndCard();
}

// ------------------------------------------------------------ 按钮 ----

void DrawAllButtonsCard()
{
    if (Fluent::BeginCard("all_buttons"))
    {
        Fluent::TextSubtitle("按钮 Button / IconButton / ToggleButton");
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(DemoSc(8.0f), DemoSc(8.0f)));
        if (Fluent::Button("Standard")) g_demo.clicks++;
        DemoMark("all-btn");
        ImGui::SameLine();
        if (Fluent::AccentButton("Accent")) g_demo.clicks++;
        ImGui::SameLine();
        if (Fluent::SubtleButton("Subtle")) g_demo.clicks++;
        ImGui::SameLine();
        if (Fluent::HyperlinkButton("Hyperlink")) g_demo.clicks++;
        Fluent::TextCaption("四种变体: Standard / Accent / Subtle / Hyperlink");
        if (Fluent::ButtonEx("ButtonEx 固定宽 220", Fluent::ButtonVariant::Standard, ImVec2(DemoSc(220.0f), 0.0f))) g_demo.clicks++;
        ImGui::SameLine();
        if (Fluent::ButtonEx("ButtonEx 占满剩余宽度", Fluent::ButtonVariant::Subtle, ImVec2(-1.0f, 0.0f))) g_demo.clicks++;
        if (Fluent::IconButton(Fluent::Icon::Search, "搜索")) g_demo.clicks++;
        ImGui::SameLine();
        if (Fluent::IconButton(Fluent::Icon::Settings, "设置")) g_demo.clicks++;
        ImGui::SameLine();
        if (Fluent::IconButton(Fluent::Icon::Add, "新建")) g_demo.clicks++;
        ImGui::SameLine();
        if (Fluent::IconButton(Fluent::Icon::Delete, "删除")) g_demo.clicks++;
        ImGui::SameLine();
        if (Fluent::ToggleButton("锁定", &g_demo.togglebtn, "已锁定", "未锁定")) g_demo.clicks++;
        ImGui::SameLine();
        ImGui::BeginDisabled();
        Fluent::Button("禁用按钮");
        ImGui::SameLine();
        Fluent::IconButton(Fluent::Icon::Save, "禁用图标按钮");
        ImGui::EndDisabled();
        ImGui::PopStyleVar();
        Fluent::TextCaption("点击次数: %d（图标按钮依赖图标字体; 缺失时退化为占位字形）", g_demo.clicks);
    }
    Fluent::EndCard();
}

// ------------------------------------------------------------ 选择 ----

void DrawAllSelectionCard()
{
    if (Fluent::BeginCard("all_selection"))
    {
        Fluent::TextSubtitle("选择 CheckBox / RadioButton / ToggleSwitch / Badge");
        Fluent::CheckBox("CheckBox 已勾选", &g_demo.check_auto_update);
        DemoMark("all-checkbox");
        ImGui::SameLine();
        Fluent::CheckBox("CheckBox 未勾选", &g_demo.check_analytics);
        ImGui::SameLine();
        ImGui::BeginDisabled();
        Fluent::CheckBox("禁用 CheckBox", &g_demo.check_analytics);
        ImGui::EndDisabled();
        // ToggleSwitch 把标签画在控件上方(PreLabel), 多个开关放在同一行会互相挤掉, 因此逐个独占一行
        Fluent::ToggleSwitch("ToggleSwitch 开启", &g_demo.switch_notify, "开", "关");
        Fluent::ToggleSwitch("ToggleSwitch 关闭", &g_demo.switch_anim, "启用", "停用");
        ImGui::BeginDisabled();
        Fluent::ToggleSwitch("禁用 ToggleSwitch", &g_demo.switch_anim, "开", "关");
        ImGui::EndDisabled();

        Fluent::Separator();
        Fluent::TextBody("RadioButton（int* 分组）:");
        Fluent::RadioButton("紧凑", &g_demo.radio, 0);
        ImGui::SameLine();
        Fluent::RadioButton("默认", &g_demo.radio, 1);
        ImGui::SameLine();
        Fluent::RadioButton("宽松", &g_demo.radio, 2);

        Fluent::TextBody("RadioButton（bool* 分组，互斥由调用方维护）:");
        if (Fluent::RadioButton("选项 A", &g_demo.all_rb_bool_a, true)) g_demo.all_rb_bool_b = false;
        ImGui::SameLine();
        if (Fluent::RadioButton("选项 B", &g_demo.all_rb_bool_b, true)) g_demo.all_rb_bool_a = false;

        Fluent::TextBody("RadioButton（手动激活判定）:");
        if (Fluent::RadioButton("把分组设为“默认”", g_demo.radio == 1)) g_demo.radio = 1;
        ImGui::SameLine();
        Fluent::Badge("NEW", Fluent::g_palette.Success);
        ImGui::SameLine();
        Fluent::Badge("v0.3.0", Fluent::g_palette.Accent);
        ImGui::SameLine();
        Fluent::Badge("警告", Fluent::g_palette.Warning);
        ImGui::SameLine();
        Fluent::Badge("错误", Fluent::g_palette.Error);
        ImGui::SameLine();
        Fluent::Badge("默认底色");
    }
    Fluent::EndCard();
}

// ------------------------------------------------------------ 文本输入 ----

void DrawAllTextInputCard()
{
    static char readonly_text[] = "只读内容 (ReadOnly)";
    if (Fluent::BeginCard("all_text_input"))
    {
        Fluent::TextSubtitle("文本输入 InputText");
        ImGui::PushItemWidth(DemoSc(360.0f));
        Fluent::InputText("单行文本", g_demo.name, IM_COUNTOF(g_demo.name));
        Fluent::InputText("密码 (Password)", g_demo.all_password, IM_COUNTOF(g_demo.all_password),
                          ImGuiInputTextFlags_Password);
        Fluent::InputText("只读 (ReadOnly)", readonly_text, IM_COUNTOF(readonly_text),
                          ImGuiInputTextFlags_ReadOnly);
        ImGui::PopItemWidth();
        Fluent::InputTextMultiline("多行文本", g_demo.desc, IM_COUNTOF(g_demo.desc), ImVec2(-1.0f, DemoSc(80.0f)));
        Fluent::TextCaption("输入类控件转发 ImGuiInputTextFlags: Password / ReadOnly / EnterReturnsTrue 等。");
    }
    Fluent::EndCard();
}

// ------------------------------------------------------------ 数值 ----

void DrawAllNumericCard()
{
    if (Fluent::BeginCard("all_numeric"))
    {
        Fluent::TextSubtitle("数值 NumberBox / Input* / Drag* / Slider*");
        ImGui::PushItemWidth(DemoSc(280.0f));
        Fluent::InputInt("InputInt", &g_demo.all_input_int, 1, 10);
        Fluent::InputFloat("InputFloat", &g_demo.all_input_float, 0.1f, 1.0f, "%.2f");
        Fluent::InputDouble("InputDouble", &g_demo.all_input_double, 0.01, 1.0, "%.4f");
        Fluent::NumberInt("NumberInt", &g_demo.nb_count, 1, 0, 99);
        Fluent::NumberFloat("NumberFloat", &g_demo.nb_zoom, 0.1f, 0.5f, 4.0f, "%.1f");
        Fluent::DragFloat("DragFloat", &g_demo.drag_x, 0.5f, -100.0f, 100.0f, "%.1f");
        Fluent::DragInt("DragInt", &g_demo.drag_n, 1.0f, 0, 100, "%d");
        Fluent::SliderInt("SliderInt", &g_demo.volume, 0, 100, "%d%%");
        Fluent::SliderFloat("SliderFloat", &g_demo.opacity, 0.0f, 100.0f, "%.0f%%");
        ImGui::PopItemWidth();
        Fluent::TextCaption("Input* 为提交式输入; Number* 带步进按钮与范围钳制; Drag* 支持拖拽 / Ctrl+点击输入; Slider* 带轨道。");
    }
    Fluent::EndCard();
}

// ------------------------------------------------------------ 颜色 ----

void DrawAllColorCard()
{
    if (Fluent::BeginCard("all_color"))
    {
        Fluent::TextSubtitle("颜色 ColorEdit / ColorPicker");
        ImGui::PushItemWidth(DemoSc(280.0f));
        Fluent::ColorEdit3("ColorEdit3", g_demo.accent_col);
        Fluent::ColorEdit4("ColorEdit4", g_demo.tint_col);
        ImGui::PopItemWidth();
        Fluent::Separator();
        ImGui::Columns(2, "all_color_cols", false);
        Fluent::ColorPicker3("ColorPicker3", g_demo.accent_col);
        ImGui::NextColumn();
        Fluent::ColorPicker4("ColorPicker4", g_demo.tint_col);
        ImGui::Columns(1);
        Fluent::TextCaption("ColorPicker3 / ColorPicker4 常驻展开; 值可被 g_palette / 自定义绘制直接复用。");
    }
    Fluent::EndCard();
}

// ------------------------------------------------------------ 组合框与高级输入 ----

void DrawAllAdvancedInputsCard()
{
    if (Fluent::BeginCard("all_advanced_inputs"))
    {
        Fluent::TextSubtitle("组合框与高级输入");
        ImGui::PushItemWidth(DemoSc(320.0f));
        if (Fluent::BeginCombo("BeginCombo", kAllThemes[g_demo.all_combo]))
        {
            for (int i = 0; i < IM_COUNTOF(kAllThemes); i++)
            {
                const bool selected = (g_demo.all_combo == i);
                if (ImGui::Selectable(kAllThemes[i], selected))
                    g_demo.all_combo = i;
                if (selected)
                    ImGui::SetItemDefaultFocus();
            }
            Fluent::EndCombo();
        }
        if (Fluent::BeginComboEx("BeginComboEx（弹层固定 280x140）", kAllThemes[g_demo.all_combo],
                                 ImVec2(DemoSc(280.0f), DemoSc(140.0f))))
        {
            for (int i = 0; i < IM_COUNTOF(kAllThemes); i++)
            {
                const bool selected = (g_demo.all_combo == i);
                if (ImGui::Selectable(kAllThemes[i], selected))
                    g_demo.all_combo = i;
                if (selected)
                    ImGui::SetItemDefaultFocus();
            }
            Fluent::EndCombo();
        }
        Fluent::MultiSelectComboBox("MultiSelectComboBox", kAllLanguages, IM_COUNTOF(kAllLanguages), g_demo.ext_multi);
        Fluent::SuggestBox("SuggestBox", g_demo.all_search, IM_COUNTOF(g_demo.all_search),
                           kAllSearchItems, IM_COUNTOF(kAllSearchItems), &g_demo.all_search_sel,
                           "输入关键字过滤…");
        if (g_demo.all_search_sel >= 0)
            Fluent::TextCaption("SuggestBox 上次选中: %s", kAllSearchItems[g_demo.all_search_sel]);
        Fluent::KeyBinder("KeyBinder", &g_demo.ext_hotkey);
        Fluent::CalendarPicker("CalendarPicker", &g_demo.ext_cal_y, &g_demo.ext_cal_m, &g_demo.ext_cal_d);
        ImGui::PopItemWidth();

        Fluent::TextBody("Roller 滚轮选择器:");
        Fluent::Roller("Roller", kAllQuality, IM_COUNTOF(kAllQuality), &g_demo.ext_roller, 3, 240.0f);
        Fluent::TextCaption("多选状态: C++=%d Rust=%d Python=%d C#=%d",
                            (int)g_demo.ext_multi[0], (int)g_demo.ext_multi[1],
                            (int)g_demo.ext_multi[2], (int)g_demo.ext_multi[3]);
        Fluent::TextCaption("当前日期: %04d-%02d-%02d · 质量档位: %s",
                            g_demo.ext_cal_y, g_demo.ext_cal_m, g_demo.ext_cal_d, kAllQuality[g_demo.ext_roller]);
    }
    Fluent::EndCard();
}

// ------------------------------------------------------------ 列表 / 树 ----

void DrawAllListTreeCard()
{
    if (Fluent::BeginCard("all_list_tree"))
    {
        Fluent::TextSubtitle("列表与树 ListBox / Selectable / Tree / CollapsingHeader");
        if (Fluent::BeginListBox("ListBox", ImVec2(DemoSc(300.0f), DemoSc(200.0f))))
        {
            for (int i = 0; i < IM_COUNTOF(kAllListItems); i++)
            {
                if (Fluent::Selectable(kAllListItems[i], g_demo.list_sel == i))
                    g_demo.list_sel = i;
            }
            Fluent::EndListBox();
        }
        ImGui::SameLine();
        ImGui::BeginGroup();
        Fluent::TextCaption("Selectable(bool*) 支持多选:");
        Fluent::Selectable("条目 A", &g_demo.all_list_a);
        Fluent::Selectable("条目 B", &g_demo.all_list_b);
        Fluent::TextCaption("当前选中: %s", kAllListItems[g_demo.list_sel]);
        ImGui::EndGroup();

        Fluent::Separator();
        if (Fluent::TreeNodeEx("TreeNodeEx（默认展开）", true))
        {
            Fluent::TextBody("TreeNodeEx 的子项内容");
            if (Fluent::TreeNode("TreeNode（默认折叠）"))
            {
                Fluent::TextBody("嵌套内容");
                Fluent::TreePop();
            }
            Fluent::TreePop();
        }
        if (Fluent::CollapsingHeader("CollapsingHeader（Expander）", true))
            Fluent::TextBody("Expander 内容不缩进, 也不需要 TreePop。");
    }
    Fluent::EndCard();
}

// ------------------------------------------------------------ 表格 / 选项卡 / 图表 / LCD ----

void DrawAllDataViewsCard()
{
    if (Fluent::BeginCard("all_data_views"))
    {
        Fluent::TextSubtitle("表格 / 选项卡 / 图表 / LCD");
        if (Fluent::BeginTable("all_table", 4,
                               ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_Resizable |
                               ImGuiTableFlags_ScrollY,
                               ImVec2(0.0f, DemoSc(220.0f))))
        {
            ImGui::TableSetupColumn("名称");
            ImGui::TableSetupColumn("类型");
            ImGui::TableSetupColumn("状态");
            ImGui::TableSetupColumn("大小");
            ImGui::TableHeadersRow();
            for (int i = 0; i < 12; i++)
            {
                ImGui::TableNextRow();
                ImGui::TableSetColumnIndex(0); ImGui::Text("资源 %d", i + 1);
                ImGui::TableSetColumnIndex(1); ImGui::Text("%s", (i % 2) ? "动画" : "图标");
                ImGui::TableSetColumnIndex(2); ImGui::Text("%s", (i % 2) ? "已同步" : "本地");
                ImGui::TableSetColumnIndex(3); ImGui::Text("%.1f KB", (i + 1) * 8.25f);
            }
            Fluent::EndTable();
        }

        Fluent::Separator();
        if (Fluent::BeginTabBar("all_tabbar"))
        {
            if (Fluent::BeginTabItem("常规"))
            {
                Fluent::TextBody("常规选项卡内容。");
                Fluent::EndTabItem();
            }
            if (Fluent::BeginTabItem("高级"))
            {
                Fluent::TextBody("高级选项卡内容。");
                Fluent::EndTabItem();
            }
            if (Fluent::BeginTabItem("可关闭", &g_demo.all_tab_close))
            {
                Fluent::TextBody("点标签右侧的叉即可关闭这个选项卡。");
                Fluent::EndTabItem();
            }
            Fluent::EndTabBar();
        }
        if (!g_demo.all_tab_close)
        {
            if (Fluent::SubtleButton("重新打开“可关闭”选项卡"))
                g_demo.all_tab_close = true;
        }

        Fluent::Separator();
        const float t = g_opt.frozen ? 0.0f : (float)ImGui::GetTime();
        for (int i = 0; i < IM_COUNTOF(g_demo.plot); i++)
            g_demo.plot[i] = sinf(i * 0.35f + t) * 0.5f + 0.5f;
        Fluent::PlotLines("PlotLines", g_demo.plot, IM_COUNTOF(g_demo.plot), 0, "wave", 0.0f, 1.0f);
        Fluent::PlotHistogram("PlotHistogram", g_demo.plot, IM_COUNTOF(g_demo.plot), 0, "hist", 0.0f, 1.0f);

        Fluent::Separator();
        Fluent::TextBody("LCDNumber:");
        Fluent::LCDNumber("LCDNumber", g_demo.ext_lcd, 8, 1, 56.0f);
        ImGui::PushItemWidth(DemoSc(280.0f));
        Fluent::SliderFloat("LCD 输入值", &g_demo.ext_lcd, -9999.0f, 99999.0f, "%.1f");
        ImGui::PopItemWidth();
    }
    Fluent::EndCard();
}

// ------------------------------------------------------------ 布局 / 工具栏 / 状态栏 ----

void DrawAllLayoutCard()
{
    if (Fluent::BeginCard("all_layout"))
    {
        Fluent::TextSubtitle("布局 Card / Separator / Breadcrumb / ToolBar / FlowLayout / StatusBar");
        Fluent::TextCaption("BreadcrumbBar:");
        const int crumb = Fluent::BreadcrumbBar("all_crumbs", kAllCrumbs, IM_COUNTOF(kAllCrumbs));
        if (crumb >= 0)
            g_demo.ext_crumb = crumb;
        Fluent::Separator();

        if (Fluent::BeginToolBar("all_toolbar", 44.0f))
        {
            if (Fluent::ToolButton("新建", Fluent::Icon::Add)) g_demo.clicks++;
            if (Fluent::ToolButton("保存", Fluent::Icon::Save)) g_demo.clicks++;
            Fluent::ToolBarSeparator();
            if (Fluent::ToolButton("选中", Fluent::Icon::CheckMark, true)) g_demo.clicks++;
            if (Fluent::ToolButton("更多", Fluent::Icon::More, false, true)) g_demo.clicks++;
        }
        Fluent::EndToolBar();

        Fluent::Separator();
        Fluent::TextCaption("FlowLayoutNext（按控件宽度自动换行）:");
        for (int i = 0; i < IM_COUNTOF(kAllTags); i++)
        {
            const float w = AllButtonWidth(kAllTags[i]);
            if (i > 0)
                Fluent::FlowLayoutNext(w);
            if (Fluent::ButtonEx(kAllTags[i], Fluent::ButtonVariant::Subtle, ImVec2(w, 0.0f)))
                g_demo.clicks++;
        }

        Fluent::Separator();
        if (Fluent::BeginStatusBar("all_statusbar", 28.0f))
        {
            Fluent::StatusBarText("就绪");
            Fluent::StatusBarText("全部控件");
            Fluent::StatusBarTextRight("UTF-8 · DPI 感知");
        }
        Fluent::EndStatusBar();
    }
    Fluent::EndCard();
}

// ------------------------------------------------------------ 进度 ----

void DrawAllProgressCard()
{
    if (Fluent::BeginCard("all_progress"))
    {
        Fluent::TextSubtitle("进度 ProgressBar / ProgressRing");
        Fluent::ProgressBar(g_demo.progress, ImVec2(-1.0f, 0.0f), "ProgressBar（自动进度）");
        Fluent::ProgressBar(0.62f, ImVec2(DemoSc(320.0f), 0.0f), "ProgressBar（固定 62%%）");
        ImGui::SameLine();
        Fluent::ProgressRing(40.0f);
        ImGui::SameLine();
        Fluent::ProgressRing(28.0f);
        ImGui::SameLine();
        Fluent::TextCaption("ProgressRing 为不确定进度, 每帧调用即可");
    }
    Fluent::EndCard();
}

// ------------------------------------------------------------ 菜单 / 弹层 / 提示 ----

void DrawAllMenusCard()
{
    if (Fluent::BeginCard("all_menus"))
    {
        Fluent::TextSubtitle("菜单 / 弹出层 / 工具提示");

        // 窗口内菜单条
        // 高度由内容决定: 固定像素高度在高 DPI 下装不下菜单条+标题, 会冒出内部滚动条
        ImGui::BeginChild("all_menubar_host", ImVec2(0.0f, 0.0f),
                          ImGuiChildFlags_Borders | ImGuiChildFlags_AutoResizeY, ImGuiWindowFlags_MenuBar);
        if (Fluent::BeginMenuBar())
        {
            if (Fluent::BeginMenu("文件"))
            {
                Fluent::MenuItem("新建", "Ctrl+N");
                Fluent::MenuItem("打开…", "Ctrl+O", false, false);
                Fluent::MenuItem("自动保存", nullptr, &g_demo.menu_new);
                Fluent::EndMenu();
            }
            if (Fluent::BeginMenu("视图"))
            {
                if (Fluent::BeginMenu("缩放"))
                {
                    Fluent::MenuItem("100%");
                    Fluent::MenuItem("150%");
                    Fluent::EndMenu();
                }
                Fluent::MenuItem("禁用条目", nullptr, false, false);
                Fluent::EndMenu();
            }
            Fluent::EndMenuBar();
        }
        Fluent::TextCaption("BeginMenuBar / BeginMenu / MenuItem / EndMenuBar（窗口内菜单条）");
        ImGui::EndChild();

        Fluent::Separator();
        if (Fluent::Button("打开 BeginPopup"))
            ImGui::OpenPopup("all_popup");
        DemoMark("all-popup");
        if (Fluent::BeginPopup("all_popup"))
        {
            Fluent::MenuItem("普通菜单项", "Ctrl+1");
            Fluent::MenuItem("已选中项", nullptr, true, true);
            Fluent::MenuItem("禁用项", nullptr, false, false);
            ImGui::Separator();
            if (Fluent::BeginMenu("子菜单"))
            {
                Fluent::MenuItem("子项 A");
                Fluent::MenuItem("子项 B");
                Fluent::EndMenu();
            }
            Fluent::EndPopup();
        }
        ImGui::SameLine();
        Fluent::Button("右键点我（BeginPopupContextItem）");
        if (Fluent::BeginPopupContextItem("all_ctx"))
        {
            Fluent::MenuItem("上下文菜单项 1");
            Fluent::MenuItem("上下文菜单项 2", "Del");
            Fluent::EndPopup();
        }
        ImGui::SameLine();
        Fluent::Button("悬停：BeginTooltip");
        if (ImGui::IsItemHovered())
        {
            if (Fluent::BeginTooltip())
            {
                Fluent::TextSubtitle("Fluent::BeginTooltip");
                Fluent::TextBody("多行、可排版的结构化提示。");
                Fluent::EndTooltip();
            }
        }
        ImGui::SameLine();
        Fluent::Button("悬停：Tooltip");
        if (ImGui::IsItemHovered())
            Fluent::Tooltip("Fluent::Tooltip 是纯文本简写。");
    }
    Fluent::EndCard();
}

// ------------------------------------------------------------ 反馈: Toast / MessageBar / Dialog ----

void DrawAllFeedbackCard()
{
    if (Fluent::BeginCard("all_feedback"))
    {
        Fluent::TextSubtitle("反馈 Toast / MessageBar / ContentDialog");
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(DemoSc(8.0f), DemoSc(8.0f)));

        if (Fluent::Button("Toast: Info"))
            Fluent::Toasts().Show("信息", "ToastManager::Show 的直接调用。", Fluent::ToastVariant::Info);
        DemoMark("all-toast");
        ImGui::SameLine();
        if (Fluent::Button("Toast: Success"))
            Fluent::ShowToast("成功", "操作已经完成。", Fluent::ToastVariant::Success);
        ImGui::SameLine();
        if (Fluent::Button("Toast: Warning"))
            Fluent::ShowToast("警告", "请先检查输入。", Fluent::ToastVariant::Warning);
        ImGui::SameLine();
        if (Fluent::Button("Toast: Error"))
            Fluent::ShowToast("错误", "设备没有响应。", Fluent::ToastVariant::Error);
        ImGui::SameLine();
        if (Fluent::Button("Toast: 清空"))
            Fluent::Toasts().Clear();
        ImGui::SameLine();
        if (Fluent::Button("Toast: 上限 6"))
            Fluent::Toasts().SetMaxVisible(6);
        Fluent::TextCaption("Toasts().Count() = %d · 上限 = %d", Fluent::Toasts().Count(), Fluent::Toasts().max_visible);

        Fluent::Separator();

        if (Fluent::Button("MessageBar: 八方向"))
        {
            Fluent::MessageBars().SetMaxVisible(8);
            for (int i = 0; i < 8; i++)
            {
                char title[64];
                snprintf(title, sizeof(title), "MessageBar: %s", kAllBarTitles[i]);
                Fluent::MessageBars().Show(title, "八个方向各自贴边并自动堆叠。",
                                           (Fluent::ToastVariant)(i % 4),
                                           (Fluent::MessageBarPosition)i, 10.0f);
            }
        }
        ImGui::SameLine();
        if (Fluent::Button("MessageBar: 清空"))
            Fluent::MessageBars().Clear();
        ImGui::SameLine();
        if (Fluent::Button("MessageBar: 上限 3"))
            Fluent::MessageBars().SetMaxVisible(3);
        Fluent::TextCaption("MessageBars().Count() = %d · 上限 = %d", Fluent::MessageBars().Count(),
                            Fluent::MessageBars().max_visible);

        Fluent::Separator();

        if (Fluent::Button("Dialog: 是 / 否"))
            Fluent::OpenDialog("all_yesno");
        DemoMark("all-dialog-open");
        ImGui::SameLine();
        if (Fluent::Button("Dialog: 是 / 否 / 取消"))
            Fluent::OpenDialog("del");
        ImGui::SameLine();
        if (Fluent::Button("Dialog: 一步式消息框"))
            Fluent::OpenDialog("tip");
        ImGui::SameLine();
        if (Fluent::Button("Dialog: 带输入框"))
            Fluent::OpenDialog("ask");
        ImGui::SameLine();
        if (Fluent::Button("Dialog: CloseDialog 强制关闭"))
            Fluent::CloseDialog("all_yesno");
        Fluent::TextCaption("IsDialogOpen(\"all_yesno\") = %s · 最后一次结果: %d",
                            Fluent::IsDialogOpen("all_yesno") ? "true" : "false",
                            (int)g_demo.last_result);
        ImGui::PopStyleVar();
    }
    Fluent::EndCard();
}

} // namespace

void DrawAllControlsPage()
{
    DrawAllTextCard();
    DrawAllButtonsCard();
    DrawAllSelectionCard();
    DrawAllTextInputCard();
    DrawAllNumericCard();
    DrawAllColorCard();
    DrawAllAdvancedInputsCard();
    DrawAllListTreeCard();
    DrawAllDataViewsCard();
    DrawAllLayoutCard();
    DrawAllProgressCard();
    DrawAllMenusCard();
    DrawAllFeedbackCard();
}
