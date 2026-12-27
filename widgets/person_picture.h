// widgets/person_picture.h - 圆形头像(WinUI PersonPicture)
#ifndef IM_FLUENT_WIDGET_PERSON_PICTURE_H
#define IM_FLUENT_WIDGET_PERSON_PICTURE_H

namespace Fluent {

// 圆形头像: image 非 0 时裁成圆形显示, 否则用底色 + initials 首字母。
// size 是逻辑像素(会随字号缩放)。online 为 true 时在右下角画绿色在线状态点。
// 传入 source_size 时按 Cover 方式裁剪图片, 否则直接铺满圆形。
IMGUI_API void PersonPicture(const char* initials, float size = 48.0f, ImTextureID image = 0,
                             const ImVec2& source_size = ImVec2(0, 0), bool online = false);

} // namespace Fluent
#endif
