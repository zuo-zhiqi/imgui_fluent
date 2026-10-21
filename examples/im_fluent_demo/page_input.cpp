// examples/im_fluent_demo/page_input.cpp - 导航页: 输入
#include "demo.h"

void DrawInputPage()
{
    if (Fluent::BeginCard("card_input"))
    {
        Fluent::TextSubtitle("输入");
        Fluent::InputText("昵称", g_demo.name, IM_COUNTOF(g_demo.name));
        Fluent::InputTextMultiline("备注", g_demo.desc, IM_COUNTOF(g_demo.desc), ImVec2(-1.0f, 0.0f));
        if (ImGui::IsItemHovered())
            Fluent::Tooltip("悬停 1 秒后可编辑多行文本");
    }
    Fluent::EndCard();

    if (Fluent::BeginCard("card_number"))
    {
        Fluent::TextSubtitle("数值输入 / NumberBox");
        Fluent::NumberFloat("缩放", &g_demo.nb_zoom, 0.1f, 0.5f, 4.0f, "%.1f");
        Fluent::NumberInt("数量", &g_demo.nb_count, 1, 0, 99);
        Fluent::DragFloat("偏移", &g_demo.drag_x, 0.5f, -100.0f, 100.0f, "%.1f");
        Fluent::DragInt("强度", &g_demo.drag_n, 1.0f, 0, 100, "%d");
        Fluent::InputFloat("精确值", &g_demo.nb_zoom, 0.0f, 0.0f, "%.2f");
    }
    Fluent::EndCard();

    if (Fluent::BeginCard("card_color"))
    {
        Fluent::TextSubtitle("颜色");
        Fluent::ColorEdit3("强调色", g_demo.accent_col);
        Fluent::ColorEdit4("半透明色", g_demo.tint_col);
        Fluent::ColorPicker3("取色器", g_demo.accent_col);
    }
    Fluent::EndCard();
}
