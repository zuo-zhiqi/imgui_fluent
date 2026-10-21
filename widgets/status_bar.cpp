// widgets/status_bar.cpp - 窗口底部状态栏实现
#include "im_fluent_internal.h"

namespace Fluent {
using namespace Detail;

namespace {

const char* kFirstKey = "##fluent_statusbar_first";

float StatusTextY()
{
    const float th = ImGui::GetTextLineHeight();
    return ImMax(ImGui::GetStyle().WindowPadding.y, (ImGui::GetWindowHeight() - th) * 0.5f);
}

void BeginStatusText()
{
    ImGuiStorage* st = ImGui::GetStateStorage();
    const ImGuiID key = ImGui::GetID(kFirstKey);
    if (!st->GetBool(key, true))
        ImGui::SameLine(0.0f, Sc(16.0f));
    st->SetBool(key, false);
}

} // namespace

bool BeginStatusBar(const char* str_id, float height)
{
    ImGui::PushStyleColor(ImGuiCol_ChildBg, g_palette.CardBackground);
    ImGui::PushStyleColor(ImGuiCol_Border, g_palette.Divider);
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_ChildBorderSize, ImMax(1.0f, Sc(1.0f)));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(Sc(10.0f), Sc(2.0f)));
    const bool visible = ImGui::BeginChild(str_id, ImVec2(0.0f, Sc(height)),
        ImGuiChildFlags_Borders | ImGuiChildFlags_AlwaysUseWindowPadding,
        ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_NoSavedSettings);
    ImGui::GetStateStorage()->SetBool(ImGui::GetID(kFirstKey), true);
    return visible;
}

void EndStatusBar()
{
    ImGui::EndChild();
    ImGui::PopStyleVar(3);
    ImGui::PopStyleColor(2);
}

void StatusBarText(const char* text)
{
    if (text == nullptr)
        return;
    BeginStatusText();
    ImGui::SetCursorPosY(StatusTextY());
    ImGui::PushStyleColor(ImGuiCol_Text, g_palette.TextSecondary);
    ImGui::TextUnformatted(text);
    ImGui::PopStyleColor();
}

void StatusBarTextRight(const char* text)
{
    if (text == nullptr)
        return;
    const float tw = ImGui::CalcTextSize(text).x;
    const float x = ImMax(ImGui::GetStyle().WindowPadding.x,
                          ImGui::GetWindowContentRegionMax().x - tw);
    ImGui::SameLine(0.0f, 0.0f);
    ImGui::SetCursorPosX(x);
    ImGui::SetCursorPosY(StatusTextY());
    ImGui::PushStyleColor(ImGuiCol_Text, g_palette.TextTertiary);
    ImGui::TextUnformatted(text);
    ImGui::PopStyleColor();
    ImGui::GetStateStorage()->SetBool(ImGui::GetID(kFirstKey), false);
}

} // namespace Fluent
