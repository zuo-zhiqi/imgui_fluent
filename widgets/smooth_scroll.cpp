// widgets/smooth_scroll.cpp - 滚轮平滑滚动实现
#include "im_fluent_internal.h"

namespace Fluent {
namespace {

// 滚轮归属: 从实际悬停窗口沿父链找到本窗口。路径上若有更内层的可滚动窗口,
// 滚轮应先给它(嵌套滚动区各调一次 SmoothScrollY 时只有最内层响应)。
bool OwnsWheelY(const ImGuiWindow* window)
{
    for (ImGuiWindow* w = ImGui::GetCurrentContext()->HoveredWindow; w != NULL; w = w->ParentWindow)
    {
        if (w == window)
            return true;
        if (w->ScrollMax.y > 0.0f)
            return false;
    }
    return false;
}

} // namespace

void SmoothScrollY(float rate)
{
    ImGuiWindow* window = ImGui::GetCurrentWindow();
    // 没盖 NoScrollWithMouse 时原生已经整格滚过, 再动画会滚两次
    if (window == NULL || !(window->Flags & ImGuiWindowFlags_NoScrollWithMouse))
        return;

    ImGuiStorage* st = ImGui::GetStateStorage();
    const ImGuiID key_target  = ImGui::GetID("##fluent_scroll_target");
    const ImGuiID key_display = ImGui::GetID("##fluent_scroll_display");

    const float current = window->Scroll.y;
    float target  = st->GetFloat(key_target, -1.0f);
    float display = st->GetFloat(key_display, -1.0f);
    if (target < 0.0f || display < 0.0f)
        target = display = current; // 首次

    // 拖动滚动条/键盘翻页/用户自己 SetScrollY: Begin 里已经写好原生目标, 本帧让给它。
    // 上一帧预测的偏移和实际对不上(目标被外部消费或内容变短被夹住)时同样让出,
    // 否则动画会把外部滚动的结果再拽回去。
    const bool external = window->ScrollTarget.y < FLT_MAX || fabsf(current - display) > 1.5f;
    if (external)
    {
        target = (window->ScrollTarget.y < FLT_MAX) ? window->ScrollTarget.y : current;
        target = ImClamp(target, 0.0f, window->ScrollMax.y);
        display = current;
    }
    else
    {
        const ImGuiIO& io = ImGui::GetIO();
        if (OwnsWheelY(window) && !io.KeyCtrl && io.MouseWheel != 0.0f &&
            ImGui::TestKeyOwner(ImGuiKey_MouseWheelY, window->ID))
        {
            // 步长与原生一致: 一格 5 行, 至多 0.67 个视口高
            const float max_step = window->InnerRect.GetHeight() * 0.67f;
            const float step = ImTrunc(ImMin(5.0f * window->FontRefSize, max_step));
            target -= io.MouseWheel * step;
        }

        target = ImClamp(target, 0.0f, window->ScrollMax.y);
        const float dt = ImClamp(io.DeltaTime, 0.0f, 0.1f);
        display += (target - display) * (1.0f - expf(-dt * rate));
        if (fabsf(target - display) < 0.5f)
            display = target;

        if (display != current)
            ImGui::SetScrollY(window, display); // 下一帧 Begin 生效
    }

    st->SetFloat(key_target, target);
    st->SetFloat(key_display, display);
}

} // namespace Fluent
