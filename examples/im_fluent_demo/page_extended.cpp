// examples/im_fluent_demo/page_extended.cpp - 导航页: 扩展控件
#include "demo.h"

namespace {

const char* const kCrumbs[] = { "主页", "文档", "控件库", "扩展页" };
const char* const kLanguages[] = { "C++", "Rust", "Python", "C#" };
const char* const kSearchItems[] = { "fluent", "imgui", "FLTK", "WinUI 3", "Qt Widgets", "DirectX 11" };
const char* const kQuality[] = { "低", "中", "高", "极高" };
const char* const kTags[] = { "C++", "Rust", "Python", "CMake", "Dear ImGui", "DirectX 11", "Win32", "UTF-8" };

float ButtonWidthFor(const char* text)
{
    const float scale = ImGui::GetFontSize() / 16.0f;
    return ImGui::CalcTextSize(text).x + (Fluent::g_metrics.ButtonPadX * 2.0f + 2.0f) * scale;
}

} // namespace

void DrawExtendedPage()
{
    if (Fluent::BeginCard("ext_nav_tools"))
    {
        Fluent::TextSubtitle("面包屑 BreadcrumbBar");
        const int crumb = Fluent::BreadcrumbBar("ext_crumb", kCrumbs, IM_COUNTOF(kCrumbs));
        if (crumb >= 0)
            g_demo.ext_crumb = crumb;
        Fluent::TextCaption("当前层级: %s", kCrumbs[g_demo.ext_crumb]);

        Fluent::Separator();
        Fluent::TextSubtitle("工具栏 ToolBar / ToolButton");
        if (Fluent::BeginToolBar("ext_toolbar", 44.0f))
        {
            if (Fluent::ToolButton("新建", Fluent::Icon::Add)) g_demo.clicks++;
            if (Fluent::ToolButton("保存", Fluent::Icon::Save)) g_demo.clicks++;
            Fluent::ToolBarSeparator();
            if (Fluent::ToolButton("刷新", Fluent::Icon::Refresh, true)) g_demo.clicks++;
            DemoMark("tool-refresh");
            if (Fluent::ToolButton("更多", Fluent::Icon::More, false, true)) g_demo.clicks++;
        }
        Fluent::EndToolBar();
        Fluent::TextCaption("选中项用强调色填充, has_menu 只负责画下拉箭头。");
    }
    Fluent::EndCard();

    if (Fluent::BeginCard("ext_fields"))
    {
        Fluent::TextSubtitle("多选下拉框 MultiSelectComboBox");
        ImGui::PushItemWidth(DemoSc(280.0f));
        Fluent::MultiSelectComboBox("开发语言", kLanguages, IM_COUNTOF(kLanguages), g_demo.ext_multi);
        ImGui::PopItemWidth();
        Fluent::TextCaption("全选 / 清空在弹层顶部, 摘要会自动省略超出三项的部分。");

        Fluent::Separator();
        Fluent::TextSubtitle("建议搜索框 SuggestBox");
        ImGui::PushItemWidth(DemoSc(320.0f));
        Fluent::SuggestBox("搜索控件", g_demo.ext_suggest, IM_COUNTOF(g_demo.ext_suggest),
                           kSearchItems, IM_COUNTOF(kSearchItems), &g_demo.ext_suggest_sel,
                           "输入关键字过滤…");
        ImGui::PopItemWidth();
        if (g_demo.ext_suggest_sel >= 0)
            Fluent::TextCaption("上次选中: %s", kSearchItems[g_demo.ext_suggest_sel]);

        Fluent::Separator();
        Fluent::TextSubtitle("快捷键绑定 KeyBinder");
        ImGui::PushItemWidth(DemoSc(320.0f));
        Fluent::KeyBinder("保存快捷键", &g_demo.ext_hotkey);
        ImGui::PopItemWidth();
        Fluent::TextCaption("点击后按任意键完成绑定; Esc 取消, Backspace/Delete 清除。");
    }
    Fluent::EndCard();

    if (Fluent::BeginCard("ext_date"))
    {
        Fluent::TextSubtitle("日期选择 CalendarPicker");
        Fluent::CalendarPicker("项目日期", &g_demo.ext_cal_y, &g_demo.ext_cal_m, &g_demo.ext_cal_d);
        DemoMark("calendar-open");
        Fluent::TextCaption("当前选择: %04d-%02d-%02d(点击日期框展开月历)",
                            g_demo.ext_cal_y, g_demo.ext_cal_m, g_demo.ext_cal_d);

        Fluent::Separator();
        Fluent::TextSubtitle("滚轮选择器 Roller");
        Fluent::Roller("质量档位", kQuality, IM_COUNTOF(kQuality), &g_demo.ext_roller, 3, 240.0f);
        Fluent::TextCaption("滚轮 / 拖动 / 方向键切换, 显示偏移带缓动。");
    }
    Fluent::EndCard();

    if (Fluent::BeginCard("ext_lcd"))
    {
        Fluent::TextSubtitle("数码管 LCDNumber");
        Fluent::LCDNumber("当前读数", g_demo.ext_lcd, 8, 1, 56.0f);
        ImGui::PushItemWidth(DemoSc(320.0f));
        Fluent::SliderFloat("调节读数", &g_demo.ext_lcd, -9999.0f, 99999.0f, "%.1f");
        ImGui::PopItemWidth();
        Fluent::TextCaption("七段数码管按位绘制, 超出位数时显示横线而不是裁掉高位。");
    }
    Fluent::EndCard();

    if (Fluent::BeginCard("ext_flow"))
    {
        Fluent::TextSubtitle("流式布局 FlowLayoutNext");
        for (int i = 0; i < IM_COUNTOF(kTags); i++)
        {
            const float w = ButtonWidthFor(kTags[i]);
            if (i > 0)
                Fluent::FlowLayoutNext(w);
            if (Fluent::ButtonEx(kTags[i], Fluent::ButtonVariant::Subtle, ImVec2(w, 0.0f)))
                g_demo.clicks++;
        }
        Fluent::TextCaption("按控件宽度自动换行, 调用方把下一项的宽度告诉布局。");
    }
    Fluent::EndCard();

    if (Fluent::BeginCard("ext_msgbar"))
    {
        Fluent::TextSubtitle("消息条 MessageBar(八方向)");
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(DemoSc(8.0f), DemoSc(8.0f)));
        if (Fluent::Button("顶部成功"))
            Fluent::ShowMessageBar("同步完成", "3 个文件已经更新到最新版本。",
                                   Fluent::ToastVariant::Success,
                                   Fluent::MessageBarPosition::TopCenter, 8.0f);
        DemoMark("msgbar-show");
        ImGui::SameLine();
        if (Fluent::Button("右上警告"))
            Fluent::ShowMessageBar("磁盘空间不足", "剩余空间低于 1 GB。",
                                   Fluent::ToastVariant::Warning,
                                   Fluent::MessageBarPosition::TopRight);
        ImGui::SameLine();
        if (Fluent::Button("右下错误"))
            Fluent::ShowMessageBar("连接失败", "设备没有响应, 请检查串口。",
                                   Fluent::ToastVariant::Error,
                                   Fluent::MessageBarPosition::BottomRight);
        ImGui::SameLine();
        if (Fluent::Button("左侧信息"))
            Fluent::ShowMessageBar("提示", "同位置的条目会沿着边缘自动堆叠。",
                                   Fluent::ToastVariant::Info,
                                   Fluent::MessageBarPosition::CenterLeft);
        ImGui::SameLine();
        if (Fluent::Button("全部关闭"))
            Fluent::MessageBars().Dismiss(0);
        ImGui::PopStyleVar();
        Fluent::TextCaption("队列中(含淡出): %d 条", Fluent::MessageBars().Count());
    }
    Fluent::EndCard();

    if (Fluent::BeginCard("ext_status"))
    {
        Fluent::TextSubtitle("状态栏 StatusBar");
        if (Fluent::BeginStatusBar("ext_statusbar", 28.0f))
        {
            Fluent::StatusBarText("就绪");
            Fluent::StatusBarText("扩展页");
            Fluent::StatusBarTextRight("UTF-8 | 行 1, 列 1");
        }
        Fluent::EndStatusBar();
        Fluent::TextCaption("左侧文本依次排列, 右侧文本贴住状态栏右边缘。");
    }
    Fluent::EndCard();
}
