// examples/im_fluent_demo/page_home.cpp - 导航页: 主页
#include "demo.h"

void DrawHomePage()
{
    if (Fluent::BeginCard("home_hero"))
    {
        Fluent::TextDisplay("Fluent Design");
        Fluent::TextTitle("Dear ImGui 的 WinUI 3 风格控件库");
        Fluent::TextBody("把 WinUI 3 的颜色令牌、圆角、悬停/按压动画与弹层行为搬到 Dear ImGui 上, "
                         "同时保留 ImGui 交互返回 true 的使用惯例。");
        Fluent::Separator();
        if (Fluent::AccentButton("打开全部控件"))
            g_demo.nav_page = 7;
        ImGui::SameLine();
        if (Fluent::Button("输入控件"))
            g_demo.nav_page = 2;
        ImGui::SameLine();
        if (Fluent::Button("视图控件"))
            g_demo.nav_page = 3;
        ImGui::SameLine();
        if (Fluent::SubtleButton("通知与对话框"))
            g_demo.nav_page = 5;
        ImGui::SameLine();
        Fluent::TextCaption("C++17 · Dear ImGui 1.93 docking · 57 组控件");
    }
    Fluent::EndCard();

    DrawAppearanceCard();

    if (Fluent::BeginCard("home_guide"))
    {
        Fluent::TextSubtitle("怎么逛");
        Fluent::TextBody("· “全部控件”页把全部控件按类别一次列全, 包含每种变体和主要状态。");
        Fluent::TextBody("· “组件 / 输入 / 视图 / 扩展”页按桌面应用的常见场景分组展示。");
        Fluent::TextBody("· “新增控件”页演示 InfoBar、SplitButton、ListView、RatingControl、RangeSlider、TimePicker、Chips、SettingsCard、CommandBar、TeachingTip 等新增控件。");
        Fluent::TextBody("· “通知与设置”页演示 Toast、MessageBar、对话框和 JSON 设置持久化。");
        Fluent::TextBody("· 内容区顶部菜单的“视图 → 深色模式”和外观卡片可随时切换主题。");
    }
    Fluent::EndCard();
}
