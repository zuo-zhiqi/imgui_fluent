// widgets/splitter.h - 可拖动分隔条
#ifndef IM_FLUENT_WIDGET_SPLITTER_H
#define IM_FLUENT_WIDGET_SPLITTER_H

namespace Fluent {

enum class SplitterAxis
{
    Vertical,   // 竖直分隔条, 左右两个面板; size1/size2 是两边的宽度
    Horizontal, // 水平分隔条, 上下两个面板; size1/size2 是两边的高度
};

// 可拖动分隔条。sizes 由调用方保存并在拖动时写回, 下一帧传回即可(ImGui 的分割条协议):
//   Vertical  : size1 = 左面板宽, size2 = 右面板宽; 分隔条高度取当前可用高度。
//   Horizontal: size1 = 上面板高, size2 = 下面板高; 分隔条宽度取当前可用宽度。
// thickness / min_size 为逻辑像素。返回 true 表示本帧正在被拖动。
// 用法(左右分栏):
//   ImGui::BeginChild("left", ImVec2(left_w, avail_h)); ... EndChild();
//   ImGui::SameLine(0, 0); Fluent::Splitter("split", Fluent::SplitterAxis::Vertical, 6, &left_w, &right_w);
//   ImGui::SameLine(0, 0); ImGui::BeginChild("right", ImVec2(right_w, avail_h)); ... EndChild();
IMGUI_API bool Splitter(const char* id, SplitterAxis axis, float thickness, float* size1, float* size2,
                        float min_size1 = 40.0f, float min_size2 = 40.0f);

} // namespace Fluent
#endif
