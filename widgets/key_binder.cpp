// widgets/key_binder.cpp - 单快捷键绑定器实现
#include "im_fluent_internal.h"

namespace Fluent {
using namespace Detail;

bool KeyBinder(const char* label, ImGuiKeyChord* chord)
{
    PreLabel(label);
    if (chord == nullptr)
        return false;

    char id_buf[256];
    HiddenId(id_buf, IM_COUNTOF(id_buf), "fluent_keybinder", label);
    const float h = Sc(g_metrics.ControlHeight);
    const float w = ImMax(ImGui::CalcItemWidth(), Sc(160.0f));

    const bool pressed = ImGui::InvisibleButton(id_buf, ImVec2(w, h), ImGuiButtonFlags_EnableNav);
    const ImGuiID id = ImGui::GetID(id_buf);
    ImGuiStorage* st = ImGui::GetStateStorage();
    const ImGuiID listen_key = id + 1;
    bool listening = st->GetBool(listen_key, false);
    bool changed = false;

    // 点别处立即取消监听(不能等到下一次按键, 否则会把别的输入框里的按键抢走)
    if (listening && ImGui::IsMouseClicked(ImGuiMouseButton_Left) && !ImGui::IsItemHovered())
        listening = false;
    if (pressed)
    {
        listening = !listening;
    }
    else if (listening)
    {
        // 窗口失焦/切到后台时也取消, 避免离开当前页面后仍截获按键
        if (!ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows))
            listening = false;
    }
    if (listening && !pressed)
    {
        const ImGuiIO& io = ImGui::GetIO();
        if (ImGui::IsKeyPressed(ImGuiKey_Escape, false))
        {
            listening = false;
        }
        else if (ImGui::IsKeyPressed(ImGuiKey_Backspace, false) || ImGui::IsKeyPressed(ImGuiKey_Delete, false))
        {
            *chord = ImGuiKey_None;
            listening = false;
            changed = true;
        }
        else
        {
            // 只接受键盘区(Tab..Oem102), 跳过修饰键本身与 Esc/退格/删除
            for (int k = ImGuiKey_Tab; k <= ImGuiKey_Oem102; k++)
            {
                if (k >= ImGuiKey_LeftCtrl && k <= ImGuiKey_RightSuper)
                    continue;
                if (k == ImGuiKey_Escape || k == ImGuiKey_Backspace || k == ImGuiKey_Delete)
                    continue;
                if (!ImGui::IsKeyPressed((ImGuiKey)k, false))
                    continue;

                int mods = 0;
                if (io.KeyCtrl)  mods |= ImGuiMod_Ctrl;
                if (io.KeyShift) mods |= ImGuiMod_Shift;
                if (io.KeyAlt)   mods |= ImGuiMod_Alt;
                if (io.KeySuper) mods |= ImGuiMod_Super;
                *chord = (ImGuiKeyChord)(k | mods);
                listening = false;
                changed = true;
                break;
            }
        }
    }
    st->SetBool(listen_key, listening);

    const ImGuiID anim_id = ImGui::GetID(id_buf);
    const float ah = EaseAnim(Mix2(anim_id, 1), ImGui::IsItemHovered() ? 1.0f : 0.0f);
    const ImRect r(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
    const float rounding = Sc(g_metrics.CornerRadius);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImVec4 bg = Mix(g_palette.ControlFill, g_palette.ControlFillHover, ah);
    dl->AddRectFilled(r.Min, r.Max, U32(bg), rounding);
    const ImVec4 border = listening ? g_palette.Accent : Mix(g_palette.ControlBorder, g_palette.TextTertiary, ah);
    const float t = ImMax(1.0f, Sc(listening ? 2.0f : 1.0f));
    dl->AddRect(r.Min + ImVec2(t * 0.5f, t * 0.5f), r.Max - ImVec2(t * 0.5f, t * 0.5f),
                U32(border), rounding, 0, t);
    DrawBottomBorder(dl, r, rounding, U32(g_palette.ControlBorderBottom));

    const char* text = listening ? "按下按键…" : (*chord == ImGuiKey_None ? "未绑定" : ImGui::GetKeyChordName(*chord));
    const ImVec4 txt = listening ? g_palette.AccentText
                                 : (*chord == ImGuiKey_None ? g_palette.TextTertiary : g_palette.TextPrimary);
    const ImVec2 tsz = ImGui::CalcTextSize(text);
    ImGui::PushStyleColor(ImGuiCol_Text, txt);
    ImGui::RenderText(ImVec2(r.Min.x + ImGui::GetStyle().FramePadding.x + Sc(4.0f),
                             r.GetCenter().y - tsz.y * 0.5f), text);
    ImGui::PopStyleColor();

    return changed;
}

} // namespace Fluent
