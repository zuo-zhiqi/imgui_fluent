// widgets/dialog.cpp - ContentDialog 实现(基于 ImGui modal popup)
#include "im_fluent_internal.h"
#include <string.h>

namespace Fluent {
using namespace Detail;

// OpenDialog 只记一个与窗口无关的哈希, 真正的 ImGui::OpenPopup 推迟到 BeginDialog 的
// 作用域里做 —— popup 的 ID 是按当前窗口作用域解析的, 在别的窗口里 OpenPopup 会打不开。
// CloseDialog 同理: 只记请求, 由 EndDialog 在弹窗作用域内执行关闭。
static ImGuiID    s_pending_open = 0;
static ImGuiID    s_pending_close = 0;
static ImGuiID    s_open_dialog = 0;     // 当前正在显示的对话框
static bool       s_in_dialog = false;   // 本帧是否真的 Begin 了(决定 EndDialog 是否要 EndPopup)
static DialogResult s_result = DialogResult::None;
static ImGuiContext* s_ctx = nullptr;
static bool       s_active_at_begin = false;   // BeginDialog 时是否已有活动输入项
static bool       s_prev_inner_popup = false;  // 上一帧对话框内是否开着子弹层(combo/menu)

static void SyncDialogContext()
{
    ImGuiContext* current = ImGui::GetCurrentContext();
    if (s_ctx == current)
        return;
    s_ctx = current;
    s_pending_open = 0;
    s_pending_close = 0;
    s_open_dialog = 0;
    s_in_dialog = false;
    s_result = DialogResult::None;
    s_active_at_begin = false;
    s_prev_inner_popup = false;
}

void OpenDialog(const char* id)
{
    SyncDialogContext();
    s_pending_open = ImHashStr(id);
    s_pending_close = 0;
}

void CloseDialog(const char* id)
{
    SyncDialogContext();
    const ImGuiID gid = ImHashStr(id);
    if (s_pending_open == gid)
        s_pending_open = 0;
    else if (s_open_dialog == gid)
        s_pending_close = gid;
    // 对话框既没打开也没排队: 这是空操作, 不能留下会在以后打开时立刻生效的关闭请求
}

bool IsDialogOpen(const char* id)
{
    SyncDialogContext();
    return s_open_dialog != 0 && s_open_dialog == ImHashStr(id);
}

bool BeginDialog(const char* id, const char* title, const ImVec2& size_arg)
{
    SyncDialogContext();
    // 必须在内容(InputText 等)绘制前采样: 输入框会在同一帧内消费 Enter/Esc 并清掉 ActiveId,
    // 等到 EndDialog 再查 IsAnyItemActive() 永远来不及。
    s_active_at_begin = ImGui::IsAnyItemActive();
    s_in_dialog = false;
    s_result = DialogResult::None;

    const float w = (size_arg.x > 0.0f) ? size_arg.x : Sc(g_metrics.DialogWidth);
    const ImVec2 pad(Sc(24.0f), Sc(20.0f));
    const float content_w = ImMax(Sc(120.0f), w - pad.x * 2.0f);

    const ImGuiID gid = ImHashStr(id);
    if (s_pending_open == gid)
    {
        ImGui::OpenPopup(id);
        s_pending_open = 0;
        s_pending_close = 0;
        s_prev_inner_popup = false;
    }

    const ImGuiViewport* vp = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(ImVec2(vp->WorkPos.x + vp->WorkSize.x * 0.5f,
                                    vp->WorkPos.y + vp->WorkSize.y * 0.5f),
                            ImGuiCond_Always, ImVec2(0.5f, 0.5f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, pad);
    ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding, Sc(g_metrics.OverlayCornerRadius));
    ImGui::PushStyleVar(ImGuiStyleVar_PopupBorderSize, ImMax(1.0f, Sc(1.0f)));
    ImGui::PushStyleColor(ImGuiCol_Border, g_palette.CardBorder);
    ImGui::PushStyleColor(ImGuiCol_PopupBg, g_palette.CardBackground);
    // 标题由 BeginDialog 自己按 Type Ramp 画, 不要用 ImGui 那条约 20px 的默认标题栏
    s_in_dialog = ImGui::BeginPopupModal(id, NULL,
        ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoMove
        | ImGuiWindowFlags_NoSavedSettings);
    if (!s_in_dialog)
    {
        // 未打开时没有对应的窗口, EndPopup 不能调, 压栈也必须就地弹掉
        ImGui::PopStyleColor(2);
        ImGui::PopStyleVar(3);
        s_open_dialog = 0;
        return false;
    }
    s_open_dialog = gid;

    // 宽度靠这条 Dummy 钉住: AlwaysAutoResize 下宽度由内容决定, 不钉就会随文字长短变化
    ImGui::Dummy(ImVec2(content_w, 0.0f));
    if (title && title[0] != '\0')
    {
        PushText(TextVariant::Subtitle);
        ImGui::PushStyleColor(ImGuiCol_Text, g_palette.TextPrimary);
        ImGui::TextUnformatted(title);
        ImGui::PopStyleColor();
        PopText();
        ImGui::Dummy(ImVec2(1.0f, Sc(10.0f)));
    }
    return true;
}

void DialogFooter(DialogButtons spec, const char* l1, const char* l2, const char* l3)
{
    if (!s_in_dialog)
        return;

    struct Item { const char* label; ButtonVariant variant; DialogResult role; };
    Item items[3];
    int n = 0;
    auto add = [&](const char* lbl, const char* dflt, ButtonVariant v, DialogResult r)
    {
        items[n].label = lbl && lbl[0] ? lbl : dflt;
        items[n].variant = v;
        items[n].role = r;
        n++;
    };
    switch (spec)
    {
    case DialogButtons::Ok:
        add(l1, "确定", ButtonVariant::Accent, DialogResult::Primary);
        break;
    case DialogButtons::OkCancel:
        add(l1, "确定", ButtonVariant::Accent, DialogResult::Primary);
        add(l3, "取消", ButtonVariant::Standard, DialogResult::Close);
        break;
    case DialogButtons::YesNo:
        add(l1, "是", ButtonVariant::Accent, DialogResult::Primary);
        add(l2, "否", ButtonVariant::Standard, DialogResult::Secondary);
        break;
    case DialogButtons::YesNoCancel:
        add(l1, "是", ButtonVariant::Accent, DialogResult::Primary);
        add(l2, "否", ButtonVariant::Standard, DialogResult::Secondary);
        add(l3, "取消", ButtonVariant::Standard, DialogResult::Close);
        break;
    }

    ImGui::Dummy(ImVec2(1.0f, Sc(4.0f)));
    const float gap = Sc(8.0f);
    const float min_w = Sc(88.0f);
    float ws[3], total = 0.0f;
    for (int i = 0; i < n; i++)
    {
        ws[i] = ImMax(min_w, ImGui::CalcTextSize(items[i].label).x + Sc(32.0f));
        total += ws[i];
    }
    total += gap * (n - 1);
    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + ImMax(0.0f, ImGui::GetContentRegionAvail().x - total));
    for (int i = 0; i < n; i++)
    {
        if (i > 0)
            ImGui::SameLine(0.0f, gap);
        if (ButtonEx(items[i].label, items[i].variant, ImVec2(ws[i], 0.0f)))
            s_result = items[i].role;
    }
}

DialogResult EndDialog()
{
    SyncDialogContext();
    if (!s_in_dialog)
        return DialogResult::None;

    DialogResult res = s_result;
    if (s_open_dialog != 0 && s_pending_close == s_open_dialog)
    {
        res = DialogResult::Close;
        s_pending_close = 0;
    }
    // 正在输入框里打字/对话框内有子弹层时不吃回车/Esc(它们会自己处理)
    ImGuiContext& g = *GImGui;
    const bool inner_popup = g.OpenPopupStack.Size > 1;
    const bool typing_or_popup = s_active_at_begin || ImGui::IsAnyItemActive() ||
                                 inner_popup || s_prev_inner_popup;
    s_prev_inner_popup = inner_popup;
    if (res == DialogResult::None && !typing_or_popup &&
        ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows))
    {
        if (ImGui::IsKeyPressed(ImGuiKey_Escape, false))
            res = DialogResult::Close;
        else if (!ImGui::GetIO().NavVisible && ImGui::IsKeyPressed(ImGuiKey_Enter, false))
            res = DialogResult::Primary;   // 默认按钮
    }
    if (res != DialogResult::None)
    {
        ImGui::CloseCurrentPopup();
        s_open_dialog = 0;
        s_pending_close = 0;
    }

    ImGui::EndPopup();
    ImGui::PopStyleColor(2);
    ImGui::PopStyleVar(3);
    s_in_dialog = false;
    return res;
}

bool MessageDialog(const char* id, const char* title, const char* message,
                   DialogButtons buttons, DialogResult* out_result)
{
    const bool visible = BeginDialog(id, title);
    DialogResult res = DialogResult::None;
    if (visible)
    {
        if (message && message[0])
        {
            PushText(TextVariant::Body);
            ImGui::PushStyleColor(ImGuiCol_Text, g_palette.TextPrimary);
            ImGui::TextWrapped("%s", message);
            ImGui::PopStyleColor();
            PopText();
        }
        DialogFooter(buttons);
        res = EndDialog();
    }
    else
    {
        EndDialog();
    }
    if (out_result)
        *out_result = res;
    return visible;
}

} // namespace Fluent
