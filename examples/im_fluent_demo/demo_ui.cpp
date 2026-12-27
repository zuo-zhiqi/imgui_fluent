// examples/im_fluent_demo/demo_ui.cpp - 应用外壳: 标题栏 / 导航 / 内容列 / 页面分发
#include "demo.h"

DemoState g_demo;

void DrawFluentDemo()
{
    if (!g_opt.frozen)
    {
        g_demo.progress += 0.006f * g_demo.progress_dir;
        if (g_demo.progress >= 1.0f) g_demo.progress_dir = -1;
        if (g_demo.progress <= 0.0f) g_demo.progress_dir = 1;
    }
    else
    {
        g_demo.progress = 0.42f;
    }

    // ---------------- 自绘标题栏(贴客户区顶部, 独立于内容窗口) ----------------
    Fluent::TitleBarConfig tb_cfg;
    tb_cfg.title = "WinUI 3 控件库演示";
    tb_cfg.icon  = Fluent::Icon::Home;
    Fluent::TitleBarEvents tb_ev;
    Fluent::TitleBar(tb_cfg, &tb_ev);
    if (tb_ev.minimize)
        DemoWindowMinimize();
    if (tb_ev.toggle_maximize)
        DemoWindowToggleMaximize();
    if (tb_ev.close)
        DemoWindowClose();

    // ---------------- 内容主窗口: 铺满标题栏以下的整个客户区 ----------------
    const ImGuiViewport* vp = ImGui::GetMainViewport();
    const float tb_h = Fluent::TitleBarHeight();
    const float body_h = vp->Size.y > tb_h ? vp->Size.y - tb_h : 0.0f;
    ImGui::SetNextWindowPos(ImVec2(vp->Pos.x, vp->Pos.y + tb_h), ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(vp->Size.x, body_h), ImGuiCond_Always);
    // 主窗口内边距置 0, 导航栏才能贴住窗口左边缘并占满整个高度
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
    ImGui::Begin("WinUI 3 控件库 ## fluent_demo", nullptr,
        ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus);
    ImGui::PopStyleVar(); // 内边距已在 Begin 时快照

    // ---------------- 左侧导航栏 (NavigationView) ----------------
    if (g_opt.has_page)
        g_demo.nav_page = g_opt.page;   // 脚本模式下钉死在某页, 保证同一命令同一画面
    Fluent::BeginNavigationView("fluent_nav", 200.0f);
    Fluent::NavPaneTitle("WinUI 3 演示");
    if (Fluent::NavItem("主页", Fluent::Icon::Home, g_demo.nav_page == 0)) g_demo.nav_page = 0;
    if (Fluent::NavItem("组件", 0xE734, g_demo.nav_page == 1)) g_demo.nav_page = 1;
    DemoMark("nav-components");
    if (Fluent::NavItem("输入", 0xE765, g_demo.nav_page == 2)) g_demo.nav_page = 2;
    if (Fluent::NavItem("视图", 0xE890, g_demo.nav_page == 3)) g_demo.nav_page = 3;
    DemoMark("nav-views");
    if (Fluent::NavItem("扩展", Fluent::Icon::More, g_demo.nav_page == 6)) g_demo.nav_page = 6;
    DemoMark("nav-extended");
    if (Fluent::NavItem("全部控件", 0xE71D, g_demo.nav_page == 7)) g_demo.nav_page = 7;
    DemoMark("nav-all");
    if (Fluent::NavItem("新增控件", Fluent::Icon::Add, g_demo.nav_page == 8)) g_demo.nav_page = 8;
    DemoMark("nav-new");
    if (Fluent::NavItem("通知与设置", Fluent::Icon::Info, g_demo.nav_page == 5)) g_demo.nav_page = 5;
    DemoMark("nav-notifications");
    Fluent::NavPaneFooter(1);
    if (Fluent::NavItem("设置", Fluent::Icon::Settings, g_demo.nav_page == 4)) g_demo.nav_page = 4;
    DemoMark("nav-settings");
    Fluent::EndNavigationView();

    // ---------------- 右侧内容列: 顶部菜单栏 + 可滚动内容 ----------------
    ImGui::SameLine(0, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(DemoSc(16.0f), DemoSc(10.0f)));
    // 子窗口默认会强制清零 WindowPadding, 必须显式加 AlwaysUseWindowPadding 才生效
    ImGui::BeginChild("fluent_content", ImVec2(0.0f, 0.0f), ImGuiChildFlags_AlwaysUseWindowPadding,
                      ImGuiWindowFlags_MenuBar | ImGuiWindowFlags_NoScrollWithMouse);
    Fluent::SmoothScrollY(); // 滚轮不再整格瞬移, 内容列平滑跟上
    if (g_opt.scroll >= 0.0f)
        ImGui::SetScrollY(g_opt.scroll); // 视觉回归用: 截取页面下半部分
    if (Fluent::BeginMenuBar())
    {
        if (Fluent::BeginMenu("文件"))
        {
            Fluent::MenuItem("新建", "Ctrl+N", &g_demo.menu_new);
            Fluent::MenuItem("打开…", "Ctrl+O");
            Fluent::MenuItem("保存", "Ctrl+S");
            Fluent::EndMenu();
        }
        if (Fluent::BeginMenu("视图"))
        {
            if (Fluent::MenuItem("深色模式", NULL, g_demo.dark_theme))
            {
                g_demo.dark_theme = !g_demo.dark_theme;
                Fluent::ApplyTheme(g_demo.dark_theme);
            }
            Fluent::EndMenu();
        }
        Fluent::EndMenuBar();
    }

    Fluent::TextTitle("Fluent Design 演示");
    Fluent::TextCaption("Dear ImGui 之上的 WinUI 3 风格基础控件");
    ImGui::Spacing();

    switch (g_demo.nav_page)
    {
    case 0: DrawHomePage(); break;
    case 1: DrawComponentsPage(); break;
    case 2: DrawInputPage(); break;
    case 3: DrawViewsPage(); break;
    case 4: DrawSettingsPage(); break;
    case 5: DrawNotificationsPage(); break;
    case 6: DrawExtendedPage(); break;
    case 7: DrawAllControlsPage(); break;
    case 8: DrawNewControlsPage(); break;
    default: break;
    }

    ImGui::EndChild();
    ImGui::PopStyleVar();

    // ---- 模态对话框: 固定在主窗口作用域里绘制, 与当前停在哪个导航页无关 ----
    Fluent::DialogResult res = Fluent::DialogResult::None;
    if (Fluent::BeginDialog("del", "删除文件"))
    {
        Fluent::TextBody("确定要删除选中的 3 个文件吗?此操作不可撤销。");
        Fluent::DialogFooter(Fluent::DialogButtons::YesNoCancel);
    }
    res = Fluent::EndDialog();

    {
        Fluent::DialogResult r2 = Fluent::DialogResult::None;
        Fluent::MessageDialog("tip", "提示",
            "MessageDialog 适合只有一段说明文字加标准按钮的场合, 不用自己配对 Begin/End。",
            Fluent::DialogButtons::Ok, &r2);
        if (r2 != Fluent::DialogResult::None) res = r2;
    }

    if (Fluent::BeginDialog("ask", "重命名"))
    {
        Fluent::InputText("新名称", g_demo.rename, IM_COUNTOF(g_demo.rename));
        Fluent::TextCaption("在输入框里按回车是换行/提交输入, 不会触发默认按钮。");
        Fluent::DialogFooter(Fluent::DialogButtons::OkCancel);
    }
    {
        Fluent::DialogResult r3 = Fluent::EndDialog();
        if (r3 != Fluent::DialogResult::None) res = r3;
    }
    if (Fluent::BeginDialog("all_yesno", "是否保存更改?"))
    {
        Fluent::TextBody("这是 DialogButtons::YesNo 的示例: 只有“是”和“否”两个按钮。");
        Fluent::DialogFooter(Fluent::DialogButtons::YesNo);
    }
    {
        Fluent::DialogResult r4 = Fluent::EndDialog();
        if (r4 != Fluent::DialogResult::None) res = r4;
    }
    if (res != Fluent::DialogResult::None)
        g_demo.last_result = res;

    ImGui::End();

    // ---- Toast / MessageBar 画在所有窗口之后, 保证浮在最上层 ----
    Fluent::Toasts().Render(ImVec2(-DemoSc(16.0f), -DemoSc(16.0f)));
    Fluent::MessageBars().Render(Fluent::TitleBarHeight());
}
