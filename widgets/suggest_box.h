// widgets/suggest_box.h - 带建议列表的搜索/输入框
#ifndef IM_FLUENT_WIDGET_SUGGEST_BOX_H
#define IM_FLUENT_WIDGET_SUGGEST_BOX_H
namespace Fluent {

// 输入时在下方弹出不区分大小写(ASCII)的子串匹配列表; 上/下键选择, 回车或点击采纳。
// 采纳时把完整建议写入 buf 并返回 true, 索引写入 *selected(可为 nullptr)。
// hint 是空文本时的占位提示。items 的字符串由调用方持有, 本控件不拷贝。
IMGUI_API bool SuggestBox(const char* label, char* buf, size_t buf_size,
                          const char* const* items, int count,
                          int* selected = nullptr, const char* hint = nullptr);

} // namespace Fluent
#endif
