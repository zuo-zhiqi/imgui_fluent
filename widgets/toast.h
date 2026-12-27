// widgets/toast.h - 右下角气泡通知(WinUI 式 Toast / InfoBar 观感)
#ifndef IM_FLUENT_WIDGET_TOAST_H
#define IM_FLUENT_WIDGET_TOAST_H

namespace Fluent {

enum class ToastVariant { Info, Success, Warning, Error };

struct ToastEntry {
    ImGuiID      id;
    char         title[128];
    char         body[256];
    ToastVariant variant;
    float        remain;   // 剩余停留秒数; <0 表示常驻, 需手动 Dismiss
    bool         hovered;
    bool         closing;  // 已请求关闭, 播完淡出后移除
    float        anim;     // 0=隐藏 1=完全显示, 自己按帧推进
};

// 一帧一条队列, 由 Render() 统一绘制。默认用全局实例 Toasts()。
class ToastManager {
public:
    // 入队一条通知, 返回可用于 Dismiss 的 id。title 不可为空。
    IMGUI_API ImGuiID Show(const char* title, const char* body = nullptr,
                           ToastVariant variant = ToastVariant::Info, float duration = 5.0f);
    IMGUI_API void  Dismiss(ImGuiID id);   // id==0 表示关闭全部
    IMGUI_API void  Clear();               // 不做淡出, 立即清空
    IMGUI_API int   Count() const;         // 当前仍在队列里的条数(含淡出中的)
    IMGUI_API void  SetMaxVisible(int n);  // 超限时最旧的先退出, 默认 4

    // 每帧在 ImGui::Render() 之前调用一次。
    // anchor 为最靠角那条的右下角相对工作区的位置: 负值表示距工作区右/下边缘的留白,
    // 正值表示从工作区左上角起的绝对偏移。
    // 返回本帧被点击的那条通知 id(没有被点击则为 0)。
    IMGUI_API ImGuiID Render(const ImVec2& anchor = ImVec2(-16.0f, -16.0f));

    ImVector<ToastEntry> Items;
    int max_visible = 4;
    ImGuiContext* ctx = nullptr;   // 队列所属的 ImGui 上下文; 上下文切换时自动清空

    IMGUI_API void SyncContext();
};

// 全局实例(与库其余部分一致: 单 ImGui context 用法, 无隐式写盘)。
IMGUI_API ToastManager& Toasts();
IMGUI_API ImGuiID ShowToast(const char* title, const char* body = nullptr,
                            ToastVariant variant = ToastVariant::Info, float duration = 5.0f);

} // namespace Fluent
#endif
