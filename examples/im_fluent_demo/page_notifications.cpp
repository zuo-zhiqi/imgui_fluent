// examples/im_fluent_demo/page_notifications.cpp - 导航页: 通知与设置
#include "demo.h"

#include <string.h>

static const char* DialogResultName(Fluent::DialogResult r)
{
    switch (r)
    {
    case Fluent::DialogResult::Primary:   return "主按钮(确定/是)";
    case Fluent::DialogResult::Secondary: return "次按钮(否)";
    case Fluent::DialogResult::Close:     return "取消 / Esc";
    default:                              return "还没有点过";
    }
}

void DrawNotificationsPage()
{
    if (!g_demo.cfg_path[0])
        Fluent::Settings::DefaultPath(g_demo.cfg_path, IM_COUNTOF(g_demo.cfg_path), "im_fluent_demo");

    if (Fluent::BeginCard("card_toast"))
    {
        Fluent::TextSubtitle("Toast 通知");
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(DemoSc(8.0f), DemoSc(8.0f)));
        if (Fluent::Button("普通"))
            Fluent::ShowToast("已保存", "配置文件已经写入磁盘。");
        DemoMark("toast-normal");
        ImGui::SameLine();
        if (Fluent::Button("成功"))
            Fluent::ShowToast("编译完成", "全部 42 个目标都是最新的。", Fluent::ToastVariant::Success);
        ImGui::SameLine();
        if (Fluent::Button("警告"))
            Fluent::ShowToast("磁盘空间不足", "剩余不足 1 GB, 建议先清理。", Fluent::ToastVariant::Warning);
        ImGui::SameLine();
        if (Fluent::Button("错误"))
            Fluent::ShowToast("连接失败", "无法访问设备 /dev/ttyACM0。", Fluent::ToastVariant::Error);
        DemoMark("toast-error");
        ImGui::PopStyleVar();
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(DemoSc(8.0f), DemoSc(8.0f)));
        if (Fluent::Button("长文本"))
            Fluent::ShowToast("这是一条会被折行的长通知",
                "Toast 的正文按卡片宽度自动断行, 中文没有空格也能在任意字符处折断, "
                "因此不会把卡片撑破或者把字裁掉。", Fluent::ToastVariant::Info, 8.0f);
        ImGui::SameLine();
        if (Fluent::Button("常驻(不自动关)"))
            Fluent::ShowToast("等待操作", "鼠标悬停会暂停计时, 点卡片或右上角叉关闭。",
                              Fluent::ToastVariant::Info, -1.0f);
        ImGui::SameLine();
        if (Fluent::Button("关闭全部"))
            Fluent::Toasts().Dismiss(0);
        ImGui::PopStyleVar();
        Fluent::TextCaption("队列中(含淡出): %d 条", Fluent::Toasts().Count());
    }
    Fluent::EndCard();

    if (Fluent::BeginCard("card_dialog"))
    {
        Fluent::TextSubtitle("ContentDialog 模态对话框");
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(DemoSc(8.0f), DemoSc(8.0f)));
        if (Fluent::Button("是 / 否 / 取消"))
            Fluent::OpenDialog("del");
        DemoMark("dialog-open");
        ImGui::SameLine();
        if (Fluent::Button("一步式消息框"))
            Fluent::OpenDialog("tip");
        ImGui::SameLine();
        if (Fluent::Button("带输入框"))
            Fluent::OpenDialog("ask");
        ImGui::PopStyleVar();
        Fluent::TextCaption("最后一次结果: %s", DialogResultName(g_demo.last_result));
    }
    Fluent::EndCard();

    if (Fluent::BeginCard("card_settings"))
    {
        Fluent::TextSubtitle("设置持久化(JSON)");
        Fluent::TextCaption("%s", g_demo.cfg_path);
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(DemoSc(8.0f), DemoSc(8.0f)));
        const bool save_clicked = Fluent::Button("保存外观页的当前值");
        DemoMark("settings-save");
        if (save_clicked)
        {
            Fluent::Settings s;
            s.SetBool("theme.dark", g_demo.dark_theme);
            s.SetInt("appearance.volume", g_demo.volume);
            s.SetFloat("appearance.opacity", g_demo.opacity);
            s.SetString("profile.name", g_demo.name);
            const bool ok = s.Save(g_demo.cfg_path);
            Fluent::ShowToast(ok ? "已保存" : "保存失败", g_demo.cfg_path,
                              ok ? Fluent::ToastVariant::Success : Fluent::ToastVariant::Error);
        }
        ImGui::SameLine();
        if (Fluent::Button("重新载入"))
        {
            Fluent::Settings s;
            if (s.Load(g_demo.cfg_path))
            {
                const bool dark = s.GetBool("theme.dark", g_demo.dark_theme);
                if (dark != g_demo.dark_theme)
                {
                    g_demo.dark_theme = dark;
                    Fluent::ApplyTheme(g_demo.dark_theme);
                }
                g_demo.volume  = (int)s.GetInt("appearance.volume", g_demo.volume);
                g_demo.opacity = (float)s.GetFloat("appearance.opacity", g_demo.opacity);
                if (s.Has("profile.name"))
                {
                    strncpy(g_demo.name, s.GetString("profile.name"), IM_COUNTOF(g_demo.name) - 1);
                    g_demo.name[IM_COUNTOF(g_demo.name) - 1] = '\0';
                }
                Fluent::ShowToast("已读取", "外观页的值已经换成文件里的内容。", Fluent::ToastVariant::Success);
            }
            else
            {
                Fluent::ShowToast("读取失败", "还没有配置文件, 先点一次保存。", Fluent::ToastVariant::Warning);
            }
        }
        ImGui::PopStyleVar();
    }
    Fluent::EndCard();
}
