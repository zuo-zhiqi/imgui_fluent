// widgets/person_picture.cpp - 圆形头像实现
#include "im_fluent_internal.h"

namespace Fluent {
using namespace Detail;

void PersonPicture(const char* initials, float size, ImTextureID image, const ImVec2& source_size, bool online)
{
    const float s = Sc(size);
    ImGui::Dummy(ImVec2(s, s));
    const ImRect r(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImVec2 c = r.GetCenter();
    const float radius = s * 0.5f;
    const float ring = ImMax(1.0f, Sc(1.0f));

    if (image != 0)
    {
        const ImageDrawInfo info = ComputeImageDraw(r.Min, r.GetSize(), source_size, ImageFit::Cover);
        dl->AddImageRounded(image, info.min, info.max, info.uv0, info.uv1, IM_COL32_WHITE, radius);
    }
    else
    {
        const ImVec4 bg = Mix(g_palette.CardBackground, g_palette.Accent, 0.28f);
        dl->AddCircleFilled(c, radius, U32(bg), 48);
        const char* text = initials ? initials : "";
        if (text[0] != '\0')
        {
            const float font_size = s * 0.38f;
            ImFont* font = g_font_semibold ? g_font_semibold : ImGui::GetFont();
            const ImVec2 tsz = font->CalcTextSizeA(font_size, FLT_MAX, 0.0f, text);
            dl->PushClipRect(r.Min, r.Max, false);
            dl->AddText(font, font_size, ImVec2(c.x - tsz.x * 0.5f, c.y - tsz.y * 0.5f),
                        U32(g_palette.TextPrimary), text);
            dl->PopClipRect();
        }
    }
    dl->AddCircle(c, radius - ring * 0.5f, U32(g_palette.ControlBorder), 48, ring);

    if (online)
    {
        const float dot_r = ImMax(Sc(4.0f), s * 0.11f);
        const ImVec2 dp(c.x + radius * 0.74f, c.y + radius * 0.74f);
        // 外圈用面板底色把状态点和头像隔开, 再画绿色圆点
        dl->AddCircleFilled(dp, dot_r + ImMax(1.5f, Sc(2.0f)), U32(g_palette.CardBackground), 24);
        dl->AddCircleFilled(dp, dot_r, U32(g_palette.Success), 24);
    }
}

} // namespace Fluent
