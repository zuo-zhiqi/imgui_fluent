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
    IMGUI_API void Dismiss(ImGuiID id);   // id==0 表示关闭全部
    IMGUI_API void Clear();
    IMGUI_API int  Count() const;         // 含淡出中的条目
    IMGUI_API void SetMaxVisible(int n);  // 默认 3

    // 每帧在 ImGui::Render() 之前调用一次, 返回本帧被点击/关闭的条目 id。
    // top_inset 从工作区顶部让出的高度(自绘标题栏的宿主传 TitleBarHeight()),
    // 上/中位置的条目会避开这段区域, 底部位置不受影响。
    IMGUI_API ImGuiID Render(float top_inset = 0.0f);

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

} // namespace Fluent
#endif
