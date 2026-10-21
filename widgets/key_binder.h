// widgets/key_binder.h - 单快捷键绑定器
#ifndef IM_FLUENT_WIDGET_KEY_BINDER_H
#define IM_FLUENT_WIDGET_KEY_BINDER_H
namespace Fluent {

// 点击进入监听, 再按任意键盘键完成绑定(可带 Ctrl/Shift/Alt/Super)。
// 监听时 Esc 取消, Backspace/Delete 清除绑定。chord 的写法与 ImGui 一致:
//   ImGuiMod_Ctrl | ImGuiKey_S
// 返回 true 表示绑定发生变化。chord 为 nullptr 时不绑定任何状态。
IMGUI_API bool KeyBinder(const char* label, ImGuiKeyChord* chord);

} // namespace Fluent
#endif
