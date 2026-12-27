// widgets/message_bar.h - 贴边消息条(八方向)队列
#ifndef IM_FLUENT_WIDGET_MESSAGE_BAR_H
#define IM_FLUENT_WIDGET_MESSAGE_BAR_H

namespace Fluent {

// 8 个贴边位置: 三个上、左右居中两个、三个下。
enum class MessageBarPosition
{
    TopLeft, TopCenter, TopRight,
    CenterLeft, CenterRight,
    BottomLeft, BottomCenter, BottomRight
};

struct MessageBarEntry
{
    ImGuiID              id;
    char                 title[128];
    char                 body[256];
    ToastVariant         variant;
    MessageBarPosition   position;
    ImWchar              icon_glyph;       // 自定义图标(0 = 按 variant 自动选)
    char                 action_label[64]; // 操作按钮文本; 空 = 没有操作按钮
    char                 dedup_key[64];    // 去重键; 相同键的新消息复用仍存活的条目
    float                remain;   // 剩余停留秒数; <0 表示常驻
    float                anim;     // 0=隐藏 1=完全显示
    bool                 hovered;
    bool                 closing;
};

// 与 Toast 相同的队列模型, 但卡片贴着工作区边缘, 同位置的条目自动堆叠。
class MessageBarManager
{
public:
    IMGUI_API ImGuiID Show(const char* title, const char* body = nullptr,
                           ToastVariant variant = ToastVariant::Info,
                           MessageBarPosition position = MessageBarPosition::TopCenter,
                           float duration = 4.0f);
    // 扩展版: action_label 非空时显示操作按钮; dedup_key 非空时复用仍存活的同键条目
    // (重置停留时间并移到队尾, 返回原 id), 避免重复刷屏。
    IMGUI_API ImGuiID ShowEx(const char* title, const char* body = nullptr,
                             ToastVariant variant = ToastVariant::Info,
                             MessageBarPosition position = MessageBarPosition::TopCenter,
                             float duration = 4.0f, const char* action_label = nullptr,
                             const char* dedup_key = nullptr, ImWchar glyph = 0);
    IMGUI_API void Dismiss(ImGuiID id);   // id==0 表示关闭全部
    IMGUI_API void Clear();
    IMGUI_API int  Count() const;         // 含淡出中的条目
    IMGUI_API void SetMaxVisible(int n);  // 默认 3

    // 每帧在 ImGui::Render() 之前调用一次, 返回本帧被点击/关闭的条目 id。
    // top_inset 从工作区顶部让出的高度(自绘标题栏的宿主传 TitleBarHeight()),
    // 上/中位置的条目会避开这段区域, 底部位置不受影响。
    // out_action 非空时, 本帧操作按钮被点击的条目 id 写入 *out_action(没点写 0)。
    IMGUI_API ImGuiID Render(float top_inset = 0.0f, ImGuiID* out_action = nullptr);

    ImVector<MessageBarEntry> Items;
    int max_visible = 3;
    ImGuiContext* ctx = nullptr;   // 队列所属的 ImGui 上下文; 上下文切换时自动清空

    IMGUI_API void SyncContext();
};

IMGUI_API MessageBarManager& MessageBars();
IMGUI_API ImGuiID ShowMessageBar(const char* title, const char* body = nullptr,
                                 ToastVariant variant = ToastVariant::Info,
                                 MessageBarPosition position = MessageBarPosition::TopCenter,
                                 float duration = 4.0f);
// 带操作按钮(可选)与去重键的消息条, 语义同 MessageBarManager::ShowEx。
IMGUI_API ImGuiID ShowMessageBarEx(const char* title, const char* body = nullptr,
                                   ToastVariant variant = ToastVariant::Info,
                                   MessageBarPosition position = MessageBarPosition::TopCenter,
                                   float duration = 4.0f, const char* action_label = nullptr,
                                   const char* dedup_key = nullptr, ImWchar glyph = 0);

} // namespace Fluent
#endif
