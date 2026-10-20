// widgets/dialog.h - WinUI ContentDialog 风格模态对话框
#ifndef IM_FLUENT_WIDGET_DIALOG_H
#define IM_FLUENT_WIDGET_DIALOG_H

namespace Fluent {

enum class DialogButtons { Ok, OkCancel, YesNo, YesNoCancel };
enum class DialogResult  { None, Primary, Secondary, Close };

// 打开/关闭一个对话框。三者都不要求在调用处与 BeginDialog 同作用域(内部按 id 哈希转发请求),
// 但 OpenDialog 需要同一帧里后面有对应的 BeginDialog, 弹窗才会真正打开。
IMGUI_API void OpenDialog(const char* id);
IMGUI_API void CloseDialog(const char* id);
IMGUI_API bool IsDialogOpen(const char* id);   // 最近一次 BeginDialog 判定为可见时为 true

// 用法(Begin/End 必须成对调用, Begin 返回 false 时 End 仍要调, 它自己是安全的):
//   if (Fluent::Button("删除")) Fluent::OpenDialog("del");
//   if (Fluent::BeginDialog("del", "删除文件")) {
//       Fluent::TextBody("确定要删除这 3 个文件吗?");
//       Fluent::DialogFooter(Fluent::DialogButtons::YesNoCancel);
//   }
//   if (Fluent::EndDialog() == Fluent::DialogResult::Primary) { ... }
//
// 标题由 BeginDialog 绘制; 对话框居中于工作区, 宽度取 size_arg.x 或 g_metrics.DialogWidth,
// 高度随内容自适应。默认按钮(Primary)响应回车, Esc 相当于点击 Close/取消。
IMGUI_API bool BeginDialog(const char* id, const char* title, const ImVec2& size_arg = ImVec2(0.0f, 0.0f));
IMGUI_API void DialogFooter(DialogButtons buttons,
                            const char* primary_label = nullptr,
                            const char* secondary_label = nullptr,
                            const char* close_label = nullptr);
IMGUI_API DialogResult EndDialog();

// 一步式消息框: 只需要标题+一段文字+标准按钮时用。返回 true 表示本帧可见。
// out_result 非空时, 仅在按钮被按下那一帧写入结果(之后为 None)。
IMGUI_API bool MessageDialog(const char* id, const char* title, const char* message,
                             DialogButtons buttons = DialogButtons::Ok, DialogResult* out_result = nullptr);

} // namespace Fluent
#endif
