// examples/im_fluent_demo/demo_cards.cpp - 多个导航页复用的卡片
#include "demo.h"

void DrawAppearanceCard()
{
    static const char* kThemeItems[] = { "跟随系统", "浅色", "深色" };
    if (Fluent::BeginCard("card_appearance"))
    {
        Fluent::TextSubtitle("外观");
        if (Fluent::ToggleSwitch("深色模式", &g_demo.dark_theme, "开", "关"))
            Fluent::ApplyTheme(g_demo.dark_theme);
        DemoMark("switch-dark");
        Fluent::SliderInt("音量", &g_demo.volume, 0, 100, "%d%%");
        Fluent::SliderFloat("不透明度", &g_demo.opacity, 0.0f, 100.0f, "%.0f%%");
        const bool theme_open = Fluent::BeginCombo("应用主题", kThemeItems[g_demo.combo_theme]);
        DemoMark("combo-theme");
        if (theme_open)
        {
            for (int i = 0; i < 3; i++)
            {
                bool is_sel = (g_demo.combo_theme == i);
                if (ImGui::Selectable(kThemeItems[i], is_sel))
                    g_demo.combo_theme = i;
            }
            Fluent::EndCombo();
        }
    }
    Fluent::EndCard();
}

void DrawSelectionCard()
{
    if (Fluent::BeginCard("card_selection"))
    {
        Fluent::TextSubtitle("选择控件");
        Fluent::CheckBox("开机自动启动", &g_demo.check_auto_update);
        DemoMark("check-auto-update");
        Fluent::CheckBox("发送匿名使用数据", &g_demo.check_analytics);
        ImGui::Spacing();
        Fluent::RadioButton("紧凑", &g_demo.radio, 0);
        Fluent::RadioButton("默认", &g_demo.radio, 1);
        Fluent::RadioButton("宽松", &g_demo.radio, 2);
        ImGui::Spacing();
        Fluent::ToggleSwitch("显示通知", &g_demo.switch_notify);
        Fluent::ToggleSwitch("动画效果", &g_demo.switch_anim);
    }
    Fluent::EndCard();
}
