// examples/im_fluent_demo/page_components.cpp - 导航页: 组件
#include "demo.h"

void DrawComponentsPage()
{
    if (Fluent::BeginCard("card_buttons"))
    {
        Fluent::TextSubtitle("按钮");
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(DemoSc(8.0f), DemoSc(8.0f)));
        if (Fluent::Button("标准按钮")) g_demo.clicks++;
        DemoMark("btn-standard");
        ImGui::SameLine();
        if (Fluent::AccentButton("强调按钮")) g_demo.clicks++;
        DemoMark("btn-accent");
        ImGui::SameLine();
        if (Fluent::SubtleButton("次要按钮")) g_demo.clicks++;
        ImGui::SameLine();
        if (Fluent::HyperlinkButton("超链接")) g_demo.clicks++;
        ImGui::SameLine();
        if (Fluent::IconButton(Fluent::Icon::Settings, "设置")) g_demo.clicks++;
        ImGui::SameLine();
        if (Fluent::IconButton(Fluent::Icon::Search, "搜索")) g_demo.clicks++;
        ImGui::PopStyleVar();

        if (Fluent::ToggleButton("锁定", &g_demo.togglebtn, "已锁定"))
            g_demo.clicks++;
        ImGui::SameLine();
        Fluent::Badge("NEW", ImVec4(0.04f, 0.60f, 0.24f, 1.0f));
        ImGui::SameLine();
        Fluent::TextCaption("点击次数: %d", g_demo.clicks);
    }
    Fluent::EndCard();

    DrawSelectionCard();

    if (Fluent::BeginCard("card_progress"))
    {
        Fluent::TextSubtitle("进度");
        Fluent::ProgressBar(g_demo.progress, ImVec2(-1.0f, 0.0f), "下载中…");
        ImGui::Spacing();
        ImGui::Columns(2, nullptr, false);
        Fluent::ProgressRing(36.0f);
        ImGui::SameLine();
        Fluent::TextCaption("ProgressRing 不确定进度");
        ImGui::NextColumn();
        Fluent::TextBody("侧边原生控件也被主题覆盖:");
        ImGui::Checkbox("原生复选框", &g_demo.check_analytics);
        ImGui::Columns(1);
    }
    Fluent::EndCard();
}
