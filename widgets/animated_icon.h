// widgets/animated_icon.h - 图标状态切换动画(交叉淡入 + 滑动)
#ifndef IM_FLUENT_WIDGET_ANIMATED_ICON_H
#define IM_FLUENT_WIDGET_ANIMATED_ICON_H

namespace Fluent {

// 在 glyph_off / glyph_on 之间按 state 切换, 状态改变时自动播放交叉淡入 + 上下滑动动画
// (指数缓动, 约 150ms 收敛)。size 为逻辑像素。纯展示控件, 不响应点击。
IMGUI_API void AnimatedIcon(const char* id, ImWchar glyph_off, ImWchar glyph_on, bool state,
                            float size = 24.0f);

} // namespace Fluent
#endif
