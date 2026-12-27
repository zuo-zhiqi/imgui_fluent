// widgets/settings_card.cpp - 声明式 SettingsCard 设置行实现
#include "im_fluent_internal.h"

namespace Fluent {
using namespace Detail;

namespace {

struct CardState
{
    ImGuiContext* ctx;
    bool opened;
    bool table_open;
    bool pushed_id;
};

ImVector<CardState>& CardStack()
{
    static ImVector<CardState> stack;
    return stack;
}

void SyncStack(ImVector<CardState>& stack)
{
    if (stack.Size > 0 && stack[stack.Size - 1].ctx != ImGui::GetCurrentContext())
        stack.resize(0);
}

} // namespace

bool BeginSettingsCard(const char* id, const char* title, const char* description)
{
    if (id == nullptr) id = "##fluent_settings_card";
    if (title == nullptr) title = "";

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(Sc(16.0f), Sc(10.0f)));
    ImGui::PushStyleColor(ImGuiCol_ChildBg, g_palette.CardBackground);
    ImGui::PushStyleColor(ImGuiCol_Border, g_palette.CardBorder);
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, Sc(g_metrics.OverlayCornerRadius));
    ImGui::PushStyleVar(ImGuiStyleVar_ChildBorderSize, ImMax(1.0f, Sc(1.0f)));
    const bool open = ImGui::BeginChild(id, ImVec2(0.0f, 0.0f),
                                        ImGuiChildFlags_AutoResizeY | ImGuiChildFlags_Borders,
                                        ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoScrollbar);
    CardState state{ImGui::GetCurrentContext(), open, false, false};
    if (open)
    {
        ImGui::PushID(id);
        state.pushed_id = true;
        ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, ImVec2(Sc(4.0f), Sc(2.0f)));
        state.table_open = ImGui::BeginTable("##settings_card_layout", 2,
                                             ImGuiTableFlags_SizingFixedFit | ImGuiTableFlags_NoSavedSettings);
        if (state.table_open)
        {
            ImGui::TableSetupColumn("info", ImGuiTableColumnFlags_WidthStretch);
            ImGui::TableSetupColumn("action", ImGuiTableColumnFlags_WidthFixed);
            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0);
            ImGui::PushStyleColor(ImGuiCol_Text, g_palette.TextPrimary);
            PushText(TextVariant::BodyStrong);
            ImGui::TextUnformatted(title);
            PopText();
            ImGui::PopStyleColor();
            if (description && description[0])
            {
                PushText(TextVariant::Caption);
                ImGui::PushStyleColor(ImGuiCol_Text, g_palette.TextSecondary);
                ImGui::PushTextWrapPos(0.0f);
                ImGui::TextUnformatted(description);
                ImGui::PopTextWrapPos();
                ImGui::PopStyleColor();
                PopText();
            }
            ImGui::TableSetColumnIndex(1);
        }
        else
        {
            ImGui::PopStyleVar(); // CellPadding
        }
    }
    ImVector<CardState>& stack = CardStack();
    SyncStack(stack);
    stack.push_back(state);
    return open;
}

void EndSettingsCard()
{
    ImVector<CardState>& stack = CardStack();
    if (stack.Size == 0)
        return;
    const CardState state = stack[stack.Size - 1];
    stack.resize(stack.Size - 1);
    if (state.ctx != ImGui::GetCurrentContext())
        return;
    if (state.opened)
    {
        if (state.table_open)
        {
            ImGui::EndTable();
            ImGui::PopStyleVar(); // CellPadding
        }
        if (state.pushed_id)
            ImGui::PopID();
    }
    // BeginChild 返回 false(被裁剪)时仍必须 EndChild
    ImGui::EndChild();
    ImGui::PopStyleVar(3);
    ImGui::PopStyleColor(2);
}

bool SettingsCard(const char* id, const char* title, const char* description, const char* action_label,
                  ButtonVariant variant)
{
    bool clicked = false;
    if (BeginSettingsCard(id, title, description))
    {
        if (action_label && action_label[0])
            clicked = ButtonEx(action_label, variant, ImVec2(0, 0));
    }
    EndSettingsCard();
    return clicked;
}

bool SettingsCardToggle(const char* id, const char* title, const char* description, bool* value)
{
    bool changed = false;
    if (BeginSettingsCard(id, title, description))
    {
        if (value != nullptr)
        {
            ImGui::PushID("##settings_toggle");
            changed = ToggleSwitch("##toggle", value, nullptr, nullptr);
            ImGui::PopID();
        }
    }
    EndSettingsCard();
    return changed;
}

} // namespace Fluent
