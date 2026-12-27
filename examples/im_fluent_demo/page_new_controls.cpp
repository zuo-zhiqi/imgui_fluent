// examples/im_fluent_demo/page_new_controls.cpp - 导航页: 新增控件(InfoBar/SplitButton/ListView/...)
#include "demo.h"

#include <string.h>
#include <stdio.h>

namespace {

const char* const kNewSegments[] = { "列表", "网格", "分栏" };
const char* const kNewListItems[] = { "config.json", "readme.md", "logo.png", "banner.jpg",
                                      "notes.txt", "build.log", "settings.ini", "license.txt" };

void SectionCaption(const char* text)
{
    ImGui::Spacing();
    Fluent::TextCaption("%s", text);
}

} // namespace

void DrawNewControlsPage()
{
    static bool info_open = true;
    static bool tip_open = false;
    static bool toggle_split = false;
    static bool expanded_parent = false;
    static bool tree_checked = true, tree_tri_open = false, tree_action_selected = true;
    static Fluent::TriState tri_state = Fluent::TriState::Mixed;
    static int selector = 0;
    static float rating = 3.5f;
    static int pips = 1;
    static int page = 0;
    static int selected_row = -1;
    static float range_min = 20.0f, range_max = 80.0f;
    static int time_h = 9, time_m = 30, time_s = 0;
    static float zoom = 100.0f;
    static bool auto_update = true, setting_switch = true, playing = false;
    static char email[64] = "not-an-email";
    static char password[64] = "hunter2";
    static char nav_search[64] = "";
    static Fluent::ChipInputState chips;
    static ImGuiSelectionBasicStorage list_selection;
    static float split_left = 0.0f, split_right = 0.0f;
    static ImVec2 tip_anchor(0.0f, 0.0f);

    // ---------------------------------------------------------------- CommandBar ----
    {
        static Fluent::CommandBarItem cmds[] = {
            { "new-open", "打开", Fluent::Icon::Folder, false, true, false },
            { "new-save", "保存", Fluent::Icon::Save, false, true, false },
            { "new-refresh", "刷新", Fluent::Icon::Refresh, false, true, false },
            { "new-copy", "复制", Fluent::Icon::Copy, false, true, true },
            { "new-delete", "删除", Fluent::Icon::Delete, false, true, false },
            { "new-settings", "设置", Fluent::Icon::Settings, true, true, false },
        };
        int hidden = 0;
        const int hit = Fluent::CommandBar("new_cmd", cmds, IM_COUNTOF(cmds), true, &hidden);
        if (hit >= 0) g_demo.clicks++;
        Fluent::TextCaption("CommandBar: 窗口变窄时主命令自动收进右侧 \"...\" 菜单(当前收起 %d 条); 点击次数 %d",
                            hidden, g_demo.clicks);
    }

    // ---------------------------------------------------------------- 反馈与弹层 ----
    if (Fluent::BeginCard("new_feedback"))
    {
        Fluent::TextSubtitle("InfoBar / Toast / MessageBar / TeachingTip");
        Fluent::TextCaption("InfoBar 是布局流里的常驻信息条; Toast/MessageBar 是浮层队列, 可带操作按钮。");
        if (Fluent::Button("重新显示 InfoBar")) info_open = true;
        ImGui::SameLine();
        if (Fluent::SubtleButton("隐藏 InfoBar")) info_open = false;
        if (Fluent::InfoBar("new_infobar", &info_open, Fluent::ToastVariant::Warning,
                            "同步冲突", "远程副本比本地新, 继续写入会覆盖 3 个文件。", "查看差异"))
        {
            Fluent::ShowToastEx("已打开差异视图", "3 个冲突文件等待处理。",
                                Fluent::ToastVariant::Success, -1.0f, "撤销", "demo-diff");
        }
        ImGui::Spacing();
        if (Fluent::Button("带操作的 Toast"))
            Fluent::ShowToastEx("文件已删除", "可以从回收站恢复。", Fluent::ToastVariant::Info,
                                6.0f, "撤销", "demo-toast");
        ImGui::SameLine();
        if (Fluent::Button("带操作的 MessageBar"))
            Fluent::ShowMessageBarEx("更新可用", "版本 0.4.0 已就绪, 重启后生效。",
                                     Fluent::ToastVariant::Info, Fluent::MessageBarPosition::TopRight,
                                     6.0f, "立即重启", "demo-msgb");
        ImGui::SameLine();
        if (Fluent::Button("打开引导气泡")) tip_open = true;
        tip_anchor = ImGui::GetItemRectMin();
        tip_anchor.x += ImGui::GetItemRectSize().x * 0.5f;
        tip_anchor.y += ImGui::GetItemRectSize().y * 0.5f;
        // TeachingTip 的 is_open 由调用方保存; 点 X / 点气泡外 / Esc 都会自动置 false
        if (Fluent::TeachingTip("new_tip", &tip_open, "引导气泡 TeachingTip",
                                "指向目标控件, 可带操作按钮。点击气泡外部或按 Esc 也可以关闭。",
                                tip_anchor, "知道了", "关闭"))
        {
            Fluent::ShowToast("已确认", "TeachingTip 操作按钮被点击。", Fluent::ToastVariant::Success);
        }
    }
    Fluent::EndCard();

    // ---------------------------------------------------------------- 按钮与选择 ----
    if (Fluent::BeginCard("new_buttons"))
    {
        Fluent::TextSubtitle("SplitButton / DropDownButton / SelectorBar / Rating / PipsPager");
        if (Fluent::DropDownButton("更多操作", Fluent::ButtonVariant::Standard, Fluent::Icon::More))
            ImGui::OpenPopup("new_dd_menu");
        if (Fluent::BeginPopup("new_dd_menu"))
        {
            if (Fluent::MenuItemIcon("复制", Fluent::Icon::Copy, "Ctrl+C")) g_demo.clicks++;
            if (Fluent::MenuItemIcon("分享", Fluent::Icon::Share)) g_demo.clicks++;
            Fluent::MenuSeparator();
            if (Fluent::MenuItemIcon("删除", Fluent::Icon::Delete, nullptr, false, false)) g_demo.clicks++;
            Fluent::EndPopup();
        }
        ImGui::SameLine();
        const Fluent::SplitButtonPart part = Fluent::SplitButton("发布", Fluent::ButtonVariant::Accent, Fluent::Icon::Upload);
        if (part == Fluent::SplitButtonPart::Primary)
            Fluent::ShowToast("已发布", nullptr, Fluent::ToastVariant::Success);
        if (part == Fluent::SplitButtonPart::Menu)
            ImGui::OpenPopup("new_split_menu");
        if (Fluent::BeginPopup("new_split_menu"))
        {
            if (Fluent::MenuItemIcon("发布到测试环境", Fluent::Icon::Upload)) g_demo.clicks++;
            if (Fluent::MenuItemIcon("发布到生产环境", Fluent::Icon::Upload)) g_demo.clicks++;
            Fluent::EndPopup();
        }
        ImGui::SameLine();
        const Fluent::SplitButtonPart tpart = Fluent::ToggleSplitButton("自动同步", &toggle_split);
        if (tpart == Fluent::SplitButtonPart::Menu)
            ImGui::OpenPopup("new_tsb_menu");
        if (Fluent::BeginPopup("new_tsb_menu"))
        {
            if (Fluent::MenuItemIcon("仅同步一次", Fluent::Icon::Sync)) g_demo.clicks++;
            Fluent::EndPopup();
        }
        Fluent::TextCaption("SplitButton 左半主操作、右半菜单; ToggleSplitButton 主区域是开关(当前: %s)。",
                            toggle_split ? "开" : "关");
        SectionCaption("SelectorBar(分段选择)");
        ImGui::PushItemWidth(DemoSc(360.0f));
        if (Fluent::SelectorBar("new_selector", kNewSegments, IM_COUNTOF(kNewSegments), &selector, true))
            g_demo.clicks++;
        ImGui::PopItemWidth();
        SectionCaption("RatingControl(可半星; 再点同值清零)");
        if (Fluent::RatingControl("new_rating", &rating, 5, true, false))
            g_demo.clicks++;
        Fluent::TextCaption("当前评分: %.1f", rating);
        SectionCaption("PipsPager(圆点分页)");
        if (Fluent::PipsPager("new_pips", &pips, 8, false, 5))
            g_demo.clicks++;
    }
    Fluent::EndCard();

    // ---------------------------------------------------------------- 输入 ----
    if (Fluent::BeginCard("new_inputs"))
    {
        Fluent::TextSubtitle("InputTextEx / ChipInput / RangeSlider / TimePicker / ListView");
        ImGui::PushItemWidth(DemoSc(360.0f));
        {
            Fluent::InputTextOptions opts;
            opts.status = Fluent::FieldStatus::Error;
            opts.message = "请输入有效的邮箱地址";
            opts.char_limit = 32;
            opts.clear_button = true;
            Fluent::InputTextEx("邮箱", email, sizeof(email), opts);
        }
        {
            Fluent::InputTextOptions opts;
            opts.flags = ImGuiInputTextFlags_Password;
            opts.status = Fluent::FieldStatus::Success;
            opts.message = "密码强度良好";
            opts.reveal_password = true;
            opts.clear_button = true;
            Fluent::InputTextEx("密码", password, sizeof(password), opts);
        }
        ImGui::Spacing();
        Fluent::ChipInput("标签", &chips, "输入后回车或顿号/逗号");
        Fluent::TextCaption("已添加 %d 个标签(Backspace 删除最后一个)。", chips.items.Size);
        ImGui::Spacing();
        Fluent::RangeSlider("价格区间", &range_min, &range_max, 0.0f, 100.0f, "%.0f");
        Fluent::TimePicker("提醒时间", &time_h, &time_m, &time_s);
        ImGui::PopItemWidth();
        SectionCaption("ListView(多选: Ctrl/Shift + 点击, 方向键/回车, Ctrl+A 全选)");
        if (Fluent::BeginListView("new_list", ImVec2(DemoSc(360.0f), 0.0f), &list_selection, true, IM_COUNTOF(kNewListItems)))
        {
            for (int i = 0; i < IM_COUNTOF(kNewListItems); ++i)
            {
                if (Fluent::ListViewItem(i, kNewListItems[i], &list_selection, Fluent::Icon::Document))
                    g_demo.clicks++;
            }
        }
        Fluent::EndListView();
        Fluent::TextCaption("已选 %d 项 / 共 %d 项", Fluent::ListViewSelectionCount(&list_selection),
                            IM_COUNTOF(kNewListItems));
    }
    Fluent::EndCard();

    // ---------------------------------------------------------------- 展开/设置/显示 ----
    if (Fluent::BeginCard("new_display"))
    {
        Fluent::TextSubtitle("Expander / SettingsCard / 显示控件");
        if (Fluent::BeginExpander("new_expander", "高级选项", "默认展开的卡片式折叠面板", true,
                                  Fluent::Icon::Settings, "2 项已启用"))
        {
            Fluent::CheckBox("启用自动更新", &auto_update);
            Fluent::TextCaption("内容缩进与内边距由 Expander 统一处理, 箭头带旋转动画。");
        }
        Fluent::EndExpander();
        ImGui::Spacing();
        if (Fluent::SettingsCardToggle("new_set_switch", "后台更新", "关闭应用后仍保持最新版本", &setting_switch))
            g_demo.clicks++;
        if (Fluent::SettingsCard("new_set_button", "清除缓存", "将删除 128 MB 临时文件", "清除"))
            Fluent::ShowToast("缓存已清除", nullptr, Fluent::ToastVariant::Success);
        if (Fluent::BeginSettingsCard("new_set_custom", "缩放", "自定义右侧控件(原生 Slider, 已套用 Fluent 主题)"))
        {
            ImGui::PushItemWidth(DemoSc(150.0f));
            ImGui::SliderFloat("##new_zoom", &zoom, 50.0f, 200.0f, "%.0f%%");
            ImGui::PopItemWidth();
        }
        Fluent::EndSettingsCard();
        Fluent::Separator();
        Fluent::AnimatedIcon("new_animicon", Fluent::Icon::Play, Fluent::Icon::Pause, playing, 26.0f);
        ImGui::SameLine();
        if (Fluent::Button(playing ? "暂停" : "播放")) playing = !playing;
        ImGui::SameLine();
        Fluent::PersonPicture("李", 40.0f, 0, ImVec2(0, 0), true);
        ImGui::SameLine();
        Fluent::TextBody("李同学 · 在线");
        ImGui::Spacing();
        Fluent::Image(0, ImVec2(DemoSc(150.0f), DemoSc(84.0f)), ImVec2(4, 3), 8.0f, Fluent::ImageFit::Cover);
        ImGui::SameLine();
        Fluent::SkeletonText(2);
        Fluent::TextCaption("无纹理时 Image 画占位; SkeletonText 用于加载占位。");
        ImGui::Spacing();
        ImGui::PushItemWidth(DemoSc(300.0f));
        Fluent::NavSearchBox("new_navsearch", nav_search, sizeof(nav_search), "搜索控件");
        ImGui::PopItemWidth();
    }
    Fluent::EndCard();

    // ---------------------------------------------------------------- 选项卡 / 树 / 表格 ----
    if (Fluent::BeginCard("new_views"))
    {
        Fluent::TextSubtitle("TabView 增强 / TreeView 增强 / Table 增强");
        if (Fluent::BeginTabBar("new_tabs", ImGuiTabBarFlags_Reorderable | ImGuiTabBarFlags_TabListPopupButton))
        {
            if (Fluent::BeginTabItemDirty("未保存.md", true))
            {
                Fluent::TextBody("带未保存圆点的标签; 拖拽可重排, 右侧 \"...\" 是溢出菜单。");
                Fluent::EndTabItem();
            }
            if (Fluent::BeginTabItemDirty("已保存.txt", false))
            {
                Fluent::TextBody("第二个标签。");
                Fluent::EndTabItem();
            }
            if (Fluent::TabBarAddButton("新建标签")) g_demo.clicks++;
            Fluent::TabBarTrailingButton("...", "更多");
            Fluent::EndTabBar();
        }
        ImGui::Spacing();
        if (Fluent::TreeNodeCheck("文档(带复选框)", &tree_checked, true, nullptr))
        {
            if (Fluent::TreeNodeCheck("readme.md", &tree_checked, false, nullptr))
                Fluent::TreePop();
            Fluent::TreePop();
        }
        tree_tri_open = Fluent::TreeNodeTriState("多选分组", &tri_state, true, nullptr);
        if (tree_tri_open)
        {
            Fluent::TextCaption("Mixed → 点击变 On, 再点变 Off。");
            Fluent::TreePop();
        }
        if (Fluent::TreeNodeEx("可操作节点", true))
        {
            if (Fluent::TreeNodeAction("new_tree_edit", Fluent::Icon::Edit, "重命名", tree_action_selected))
                Fluent::ShowToast("重命名", "TreeNodeAction 被点击。", Fluent::ToastVariant::Info);
            Fluent::TreeNodeAction("new_tree_more", Fluent::Icon::More, "更多");
            Fluent::TreePop();
        }
        SectionCaption("Table: TableSelectableRow + Pagination + TableState");
        if (Fluent::BeginTable("new_table", 3, ImGuiTableFlags_Borders, ImVec2(-1.0f, 0.0f)))
        {
            ImGui::TableSetupColumn("名称");
            ImGui::TableSetupColumn("状态");
            ImGui::TableSetupColumn("大小");
            ImGui::TableHeadersRow();
            for (int i = 0; i < 4; ++i)
            {
                ImGui::TableNextRow();
                Fluent::TableRowTint(selected_row == i, false);
                char row_id[16];
                snprintf(row_id, sizeof(row_id), "row%d", i);
                if (Fluent::TableSelectableRow(row_id, selected_row == i)) selected_row = i;
                ImGui::TableSetColumnIndex(0);
                ImGui::Text("文件 %d", i + 1);
                ImGui::TableSetColumnIndex(1);
                ImGui::TextUnformatted(i % 2 ? "已同步" : "本地");
                ImGui::TableSetColumnIndex(2);
                ImGui::Text("%.1f KB", (i + 1) * 12.5f);
            }
            Fluent::EndTable();
        }
        Fluent::Pagination("new_pages", &page, 5);
        Fluent::TableState(Fluent::TableStateKind::Empty, "没有匹配的记录", 64.0f);
    }
    Fluent::EndCard();

    // ---------------------------------------------------------------- Splitter ----
    if (Fluent::BeginCard("new_split"))
    {
        Fluent::TextSubtitle("Splitter 可拖动分栏");
        if (split_left <= 0.0f)
        {
            split_left = DemoSc(150.0f);
            split_right = DemoSc(220.0f);
        }
        if (ImGui::BeginChild("new_split_host", ImVec2(0.0f, DemoSc(112.0f)), ImGuiChildFlags_None,
                              ImGuiWindowFlags_NoScrollbar))
        {
            const float host_h = ImGui::GetContentRegionAvail().y;
            if (ImGui::BeginChild("new_split_left", ImVec2(split_left, host_h), ImGuiChildFlags_Borders | ImGuiChildFlags_AlwaysUseWindowPadding))
            {
                Fluent::TextCaption("左栏: 拖动分隔条");
            }
            ImGui::EndChild();
            ImGui::SameLine(0.0f, 0.0f);
            Fluent::Splitter("new_splitter", Fluent::SplitterAxis::Vertical, 6.0f, &split_left, &split_right, DemoSc(60.0f), DemoSc(60.0f));
            ImGui::SameLine(0.0f, 0.0f);
            if (ImGui::BeginChild("new_split_right", ImVec2((split_right > 40.0f ? split_right : 40.0f), host_h), ImGuiChildFlags_Borders | ImGuiChildFlags_AlwaysUseWindowPadding))
            {
                Fluent::TextCaption("右栏: 尺寸会随拖动更新");
            }
            ImGui::EndChild();
        }
        ImGui::EndChild();
    }
    Fluent::EndCard();
}
