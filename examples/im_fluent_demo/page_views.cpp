// examples/im_fluent_demo/page_views.cpp - 导航页: 视图
#include "demo.h"

#include <math.h>

void DrawViewsPage()
{
    if (Fluent::BeginCard("card_list"))
    {
        Fluent::TextSubtitle("列表 / ListView");
        static const char* kNav[] = { "主页", "收件箱", "日历", "联系人", "设置" };
        if (Fluent::BeginListBox("导航", ImVec2(-1.0f, 0.0f)))
        {
            for (int i = 0; i < IM_COUNTOF(kNav); i++)
                if (Fluent::Selectable(kNav[i], g_demo.list_sel == i))
                    g_demo.list_sel = i;
            Fluent::EndListBox();
        }
        Fluent::TextCaption("当前选中: %s", kNav[g_demo.list_sel]);
    }
    Fluent::EndCard();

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
            Fluent::CheckBox("启用实验性功能", &g_demo.check_analytics);
    }
    Fluent::EndCard();

    if (Fluent::BeginCard("card_tabs"))
    {
        Fluent::TextSubtitle("选项卡 / TabView");
        if (Fluent::BeginTabBar("fluent_tabs"))
        {
            if (Fluent::BeginTabItem("常规")) { g_demo.tab = 0; Fluent::TextBody("常规选项卡内容"); Fluent::EndTabItem(); }
            if (Fluent::BeginTabItem("安全")) { g_demo.tab = 1; Fluent::TextBody("安全选项卡内容"); Fluent::EndTabItem(); }
            if (Fluent::BeginTabItem("关于")) { g_demo.tab = 2; Fluent::TextBody("关于选项卡内容"); Fluent::EndTabItem(); }
            Fluent::EndTabBar();
        }
        Fluent::TextCaption("活动选项卡索引: %d", g_demo.tab);
    }
    Fluent::EndCard();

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

    if (Fluent::BeginCard("card_plot"))
    {
        Fluent::TextSubtitle("图表 / Plot");
        const float t = g_opt.frozen ? 0.0f : (float)ImGui::GetTime();
        for (int i = 0; i < IM_COUNTOF(g_demo.plot); i++)
            g_demo.plot[i] = sinf(i * 0.35f + t) * 0.5f + 0.5f;
        Fluent::PlotLines("波形", g_demo.plot, IM_COUNTOF(g_demo.plot));
        Fluent::PlotHistogram("直方图", g_demo.plot, IM_COUNTOF(g_demo.plot));
    }
    Fluent::EndCard();
}
