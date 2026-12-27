// widgets/image.cpp - 图片显示与图片按钮实现
#include "im_fluent_internal.h"

namespace Fluent {
using namespace Detail;

ImageDrawInfo ComputeImageDraw(const ImVec2& pos, const ImVec2& size, const ImVec2& source_size, ImageFit fit)
{
    ImageDrawInfo info{};
    info.min = pos;
    info.max = ImVec2(pos.x + size.x, pos.y + size.y);
    info.uv0 = ImVec2(0, 0);
    info.uv1 = ImVec2(1, 1);
    if (fit == ImageFit::Stretch || source_size.x <= 0.0f || source_size.y <= 0.0f ||
        size.x <= 0.0f || size.y <= 0.0f)
        return info;

    const float src_ar = source_size.x / source_size.y;
    const float dst_ar = size.x / size.y;
    if (fit == ImageFit::Contain)
    {
        float w = size.x, h = size.y;
        if (dst_ar > src_ar) w = h * src_ar;   // 高撑满, 左右留空
        else                 h = w / src_ar;   // 宽撑满, 上下留空
        info.min = ImVec2(pos.x + (size.x - w) * 0.5f, pos.y + (size.y - h) * 0.5f);
        info.max = ImVec2(info.min.x + w, info.min.y + h);
    }
    else // Cover
    {
        if (dst_ar > src_ar)
        {
            // 目标更宽: 裁掉源图上下
            const float crop = (1.0f - src_ar / dst_ar) * 0.5f;
            info.uv0.y = crop;
            info.uv1.y = 1.0f - crop;
        }
        else
        {
            // 目标更高: 裁掉源图左右
            const float crop = (1.0f - dst_ar / src_ar) * 0.5f;
            info.uv0.x = crop;
            info.uv1.x = 1.0f - crop;
        }
    }
    return info;
}

static void DrawImageCore(ImDrawList* dl, ImTextureID tex, const ImVec2& pos, const ImVec2& size,
                          const ImVec2& source_size, float corner_radius, ImageFit fit, const ImVec4& tint)
{
    if (size.x <= 0.0f || size.y <= 0.0f)
        return;
    const ImU32 col = ImGui::ColorConvertFloat4ToU32(tint);
    const float rounding = Sc(corner_radius);
    if (tex == 0)
    {
        const ImVec2 p_max(pos.x + size.x, pos.y + size.y);
        dl->AddRectFilled(pos, p_max, U32(g_palette.ControlFill), rounding);
        dl->AddRect(pos + ImVec2(0.5f, 0.5f), p_max - ImVec2(0.5f, 0.5f), U32(g_palette.ControlBorder), rounding, 0, ImMax(1.0f, Sc(1.0f)));
        const float side = ImMin(ImMin(size.x, size.y) * 0.45f, Sc(28.0f));
        const ImRect ir(ImVec2(pos.x + (size.x - side) * 0.5f, pos.y + (size.y - side) * 0.5f),
                        ImVec2(pos.x + (size.x + side) * 0.5f, pos.y + (size.y + side) * 0.5f));
        DrawIconGlyph(ir, Icon::Picture, U32(g_palette.TextTertiary), ImGui::GetStyle().FontSizeBase * 1.5f);
        return;
    }
    const ImageDrawInfo info = ComputeImageDraw(pos, size, source_size, fit);
    const ImVec2 p_max(info.max.x, info.max.y);
    // 图片按目标比例裁剪时把绘制裁到目标矩形内, 溢出的部分(如 Cover 的取整误差)不露出
    dl->PushClipRect(pos, ImVec2(pos.x + size.x, pos.y + size.y), false);
    dl->AddImageRounded(tex, info.min, p_max, info.uv0, info.uv1, col, rounding);
    dl->PopClipRect();
}

void Image(ImTextureID tex, const ImVec2& size_in, const ImVec2& source_size, float corner_radius,
           ImageFit fit, const ImVec4& tint)
{
    ImVec2 size = size_in;
    if (size.x <= 0.0f && source_size.x > 0.0f)
        size.x = source_size.x * (size.y > 0.0f && source_size.y > 0.0f ? size.y / source_size.y : 1.0f);
    if (size.y <= 0.0f && source_size.y > 0.0f)
        size.y = source_size.y * (size.x > 0.0f && source_size.x > 0.0f ? size.x / source_size.x : 1.0f);
    if (size.x <= 0.0f) size.x = 100.0f;
    if (size.y <= 0.0f) size.y = 100.0f;
    ImGui::Dummy(size);
    const ImVec2 pos = ImGui::GetItemRectMin();
    DrawImageCore(ImGui::GetWindowDrawList(), tex, pos, size, source_size, corner_radius, fit, tint);
}

bool ImageButton(const char* str_id, ImTextureID tex, const ImVec2& size, const ImVec2& source_size,
                 float corner_radius, ImageFit fit, const ImVec4& tint)
{
    ImGui::PushID(str_id ? str_id : "##fluent_image_button");
    const bool clicked = ImGui::InvisibleButton("##button", size, ImGuiButtonFlags_EnableNav);
    const ImGuiID id = ImGui::GetID("##button");
    const float ah = EaseAnim(Mix2(id, 1), (ImGui::IsItemHovered() && !ImGui::IsItemActive()) ? 1.0f : 0.0f);
    const float ap = EaseAnim(Mix2(id, 2), ImGui::IsItemActive() ? 1.0f : 0.0f);
    const ImRect r(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
    const float rounding = Sc(corner_radius > 0.0f ? corner_radius : g_metrics.CornerRadius);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    if (ah > 0.0f || ap > 0.0f)
    {
        const ImVec4 bg = Mix(Mix(ImVec4(0, 0, 0, 0), g_palette.SubtleHover, ah), g_palette.SubtlePressed, ap);
        dl->AddRectFilled(r.Min, r.Max, U32(bg), rounding);
    }
    DrawImageCore(dl, tex, r.Min, r.GetSize(), source_size, corner_radius, fit, tint);
    if (ImGui::IsItemFocused())
        DrawFocusRing(r, rounding);
    ImGui::PopID();
    return clicked;
}

} // namespace Fluent
