// widgets/image.h - 图片显示与图片按钮
#ifndef IM_FLUENT_WIDGET_IMAGE_H
#define IM_FLUENT_WIDGET_IMAGE_H

namespace Fluent {

enum class ImageFit { Stretch, Contain, Cover };

// 画一张图片并占据 size 的布局空间(像素, 与 ImGui::Image 一致)。
// corner_radius 是逻辑像素, 会随字号缩放。source_size 是图片原始像素尺寸:
//   - Stretch: 不关心原始比例, 直接铺满;
//   - Contain / Cover: 需要 source_size > 0 才能计算比例, 否则退化为 Stretch。
// tex 为 0 时画占位底与图标, 便于加载前占位或写测试。
IMGUI_API void Image(ImTextureID tex, const ImVec2& size, const ImVec2& source_size = ImVec2(0, 0),
                     float corner_radius = 0.0f, ImageFit fit = ImageFit::Stretch,
                     const ImVec4& tint = ImVec4(1, 1, 1, 1));

// 可点击的图片按钮(带 Fluent 悬停垫色与键盘激活)。size 为像素尺寸。
IMGUI_API bool ImageButton(const char* str_id, ImTextureID tex, const ImVec2& size,
                           const ImVec2& source_size = ImVec2(0, 0), float corner_radius = 0.0f,
                           ImageFit fit = ImageFit::Stretch, const ImVec4& tint = ImVec4(1, 1, 1, 1));

// 图片在给定矩形内按 ImageFit 计算出的实际绘制矩形与 UV(白盒辅助, 供自定义绘制与测试)。
struct ImageDrawInfo { ImVec2 min, max, uv0, uv1; };
IMGUI_API ImageDrawInfo ComputeImageDraw(const ImVec2& pos, const ImVec2& size,
                                         const ImVec2& source_size, ImageFit fit);

} // namespace Fluent
#endif
