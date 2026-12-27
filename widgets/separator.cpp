// widgets/separator.cpp - Separator 实现
#include "im_fluent_internal.h"

namespace Fluent {
using namespace Detail;

void Separator()
{
    // Dummy 不解析负宽度; 用 CalcItemSize 按"占满当前内容宽度"解析(-1),
    // 自动尺寸窗口首帧内容宽度为 0 时至少给 4px, 不会退化成 0 宽的不可见线。
    const ImVec2 sz = ImGui::CalcItemSize(ImVec2(-1.0f, Sc(12.0f)), 4.0f, Sc(12.0f));
    ImGui::Dummy(sz);
    const ImVec2 p = ImGui::GetItemRectMin(), m = ImGui::GetItemRectMax();
    const float y = (p.y + m.y) * 0.5f;
    ImGui::GetWindowDrawList()->AddLine(ImVec2(p.x, y), ImVec2(m.x, y), U32(g_palette.Divider), ImMax(1.0f, Sc(1.0f)));
}

} // namespace Fluent
