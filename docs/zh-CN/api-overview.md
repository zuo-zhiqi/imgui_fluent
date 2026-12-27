# API 总览

所有接口都在 `namespace Fluent` 下, 包含 `#include "im_fluent.h"` 即可全部拿到
(只有 `platform/win32_title_bar.h` 需要单独包含, 因为它会拉进 `windows.h`)。

约定: **交互触发的那一帧返回 `true`**, 与 ImGui 一致; `Begin*/End*` 必须成对调用,
`Begin` 返回 `false` 时 `End` 仍然要调。

- [主题与字体](#主题与字体)
- [文字](#文字)
- [按钮](#按钮)
- [选择控件](#选择控件)
- [数值与输入](#数值与输入)
- [容器与布局](#容器与布局)
- [列表与导航](#列表与导航)
- [菜单 / 提示](#菜单--提示)
- [图表](#图表)
- [弹层: Toast / MessageBar / Dialog](#弹层-toast--messagebar--dialog)
- [标题栏](#标题栏)
- [设置持久化](#设置持久化)
- [动画状态](#动画状态)

## 主题与字体

```cpp
IMGUI_API void ApplyTheme(bool dark);
IMGUI_API void SyncStyleFromPalette();
IMGUI_API bool LoadFonts(float base_size = 16.0f, bool with_cjk = true);
IMGUI_API bool LoadFonts(const FontConfig& cfg);
IMGUI_API ImFont* GetIconFont();          // 可能为 nullptr

extern IMGUI_API Palette g_palette;       // 27 个 WinUI 色彩令牌
extern IMGUI_API Metrics g_metrics;       // 14 个 WinUI 度量
```

| 接口 | 说明 |
| --- | --- |
| `ApplyTheme(dark)` | 安装 WinUI 3 主题。同时改写 `ImGuiStyle`(圆角/留白/边框/配色)与 `g_palette`, 所以原生 ImGui 控件也变成 Fluent 观感。要在 `ImGui::StyleColorsDark/Light()` 之后调。 |
| `SyncStyleFromPalette()` | 把当前 `g_palette` 重新派生同步到 `ImGuiStyle.Colors`。改完 palette 后调用即可, 不会覆盖 palette, 也会保留最近一次 `ApplyTheme(dark)` 的明暗基调。 |
| `LoadFonts(base_size, with_cjk)` | 按平台自动探测基础/半粗/中文/图标字体(Windows Segoe UI + 微软雅黑 + Segoe Fluent Icons; Linux DejaVu/Noto + Noto CJK/文泉驿, 图标字体额外探测 `WindowsFonts` / 用户字体目录 / Wine 前缀; macOS 系统字体), 把 `style.FontSizeBase` 设为 `base_size`; 成功加载的图标字体供 `IconButton`、树形箭头、NumberBox 按钮使用。字体缺失返回 `false`, 不 assert; 图标字体缺失时图标用矢量简图退化绘制。 |
| `LoadFonts(const FontConfig&)` | 显式指定 `text` / `text_bold` / `cjk` / `icons` 路径、`with_cjk`、`base_size`; 路径为空时仍自动探测。也可用环境变量 `FLUENT_FONT` / `FLUENT_FONT_BOLD` / `FLUENT_FONT_CJK` / `FLUENT_FONT_ICONS` 覆盖默认候选。 |
| `g_palette` | 未做 alpha 合成的源色(`TextPrimary`…`Info`), 控件在悬停/按压动画里混合它们。可以直接读来画自定义内容。 |
| `g_metrics` | 逻辑像素度量: `ControlHeight=32`、`CornerRadius=4`、`OverlayCornerRadius=8`、`CheckSize=20`、`SwitchW/H=40/20`、`ToastWidth=360`、`DialogWidth=420` 等。改这里即可整体调整控件比例(改完要重画一帧)。 |

`enum class ButtonVariant { Standard, Accent, Subtle, Hyperlink }`
`enum class TextVariant  { Caption, Body, BodyStrong, Subtitle, Title, Display, Count }`

## 文字

```cpp
IMGUI_API void Text(TextVariant variant, const char* fmt, ...);
IMGUI_API void ColoredText(TextVariant variant, const ImVec4& col, const char* fmt, ...);
IMGUI_API void TextCaption(const char* fmt, ...);      // 12px 次级说明
IMGUI_API void TextBody(const char* fmt, ...);         // 正文
IMGUI_API void TextSubtitle(const char* fmt, ...);     // 卡片标题
IMGUI_API void TextTitle(const char* fmt, ...);        // 页标题
IMGUI_API void TextDisplay(const char* fmt, ...);      // 大字号展示
IMGUI_API void PushText(TextVariant variant);          // 之后用原生 ImGui::Text 也带样式
IMGUI_API void PopText();
```

全部支持 `printf` 风格格式化。`PushText/PopText` 给"想用原生 `ImGui::Text` 但要保持字号与颜色"的场合。

## 按钮

```cpp
IMGUI_API bool Button(const char* label, ButtonVariant variant = ButtonVariant::Standard);
IMGUI_API bool AccentButton(const char* label);        // = Button(label, Accent)
IMGUI_API bool SubtleButton(const char* label);
IMGUI_API bool HyperlinkButton(const char* label);
IMGUI_API bool ButtonEx(const char* label, ButtonVariant variant, const ImVec2& size_arg);
IMGUI_API bool IconButton(ImWchar glyph, const char* str_id = nullptr, const ImVec2& size = ImVec2(0, 0));
IMGUI_API bool ToggleButton(const char* label, bool* value, const char* on_label = nullptr, const char* off_label = nullptr);
```

- 四种变体对应 WinUI 的 Standard / Accent / Subtle / Hyperlink Button, 悬停与按压有颜色过渡。
- `ButtonEx` 的 `size_arg.x = -1` 表示占满可用宽度。
- `IconButton` 传 Segoe 字形码点(`Fluent::Icon::Save` 等, 见 `fluent_icons.h`), 表外码点直接用数字。
  图标按 `g_metrics.IconSize`(默认 16 逻辑像素)绘制; 图标字体缺失或字体里没有该码点时画等价的
  矢量简图, `ToolButton` 的图标同样处理, 不会出现缺字 '?' 或撑出图标槽位。
- `ToggleButton` 是"按钮本体当开关", 不是 `ToggleSwitch`。

## 选择控件

```cpp
IMGUI_API bool CheckBox(const char* label, bool* value);
IMGUI_API bool RadioButton(const char* label, bool active);
IMGUI_API bool RadioButton(const char* label, bool* value, bool v_button);
IMGUI_API bool RadioButton(const char* label, int* value, int v_button);
IMGUI_API bool ToggleSwitch(const char* label, bool* value, const char* on_text = "On", const char* off_text = "Off");
IMGUI_API bool Selectable(const char* label, bool selected = false, const ImVec2& size = ImVec2(0, 0));
IMGUI_API bool Selectable(const char* label, bool* p_selected, const ImVec2& size = ImVec2(0, 0));
IMGUI_API bool BeginCombo(const char* label, const char* preview_value, ImGuiComboFlags flags = 0);
IMGUI_API void EndCombo();
IMGUI_API bool BeginComboEx(const char* label, const char* preview_value, ImVec2 popup_size,
                            ImGuiComboFlags flags = 0);
IMGUI_API bool MultiSelectComboBox(const char* label, const char* const* items, int count,
                                   bool* selected, const char* preview = nullptr);
IMGUI_API void Badge(const char* text, const ImVec4& bg = ImVec4(0, 0, 0, 0));
```

`CheckBox` / `RadioButton` 的方框与标签一起构成命中区; 选中动画(对勾、强调色填充)按帧收敛。
`Badge` 是 WinUI InfoBadge 式的小圆角标签, `bg` 省略时用强调色。

`BeginCombo/EndCombo` 包装原生 `ImGui::BeginCombo`: 标签由 `PreLabel` 画在控件上方(与库里其它控件一致,
传进去的 `label` 只参与生成 ID), 弹层条目在 `BeginCombo` 返回 `true` 时绘制; 与 ImGui 惯例一样,
返回 `false` 时 `EndCombo` 仍然要调。`BeginComboEx` 只是额外把弹层尺寸钉成 `popup_size`
(`ImGuiCond_Always`), 其余行为相同。

`MultiSelectComboBox` 的弹层里是复选框列表, 点一项不会关闭弹层, 选择变化时返回 `true`;
`selected` 是长度 `count` 的布尔数组。默认摘要显示"未选择 / 全部 / 前几项…", 传 `preview` 可覆盖。

## 数值与输入

```cpp
IMGUI_API bool InputText(const char* label, char* buf, size_t buf_size, ImGuiInputTextFlags flags = 0);
IMGUI_API bool InputTextMultiline(const char* label, char* buf, size_t buf_size,
                                  const ImVec2& size = ImVec2(-1.0f, 0.0f), ImGuiInputTextFlags flags = 0);
IMGUI_API bool InputInt(const char* label, int* v, int step = 1, int step_fast = 100, ImGuiInputTextFlags flags = 0);
IMGUI_API bool InputFloat(const char* label, float* v, float step = 0.0f, float step_fast = 0.0f, const char* fmt = "%.3f", ImGuiInputTextFlags flags = 0);
IMGUI_API bool InputDouble(const char* label, double* v, double step = 0.0, double step_fast = 0.0, const char* fmt = "%.6f", ImGuiInputTextFlags flags = 0);
IMGUI_API bool SuggestBox(const char* label, char* buf, size_t buf_size,
                          const char* const* items, int count,
                          int* selected = nullptr, const char* hint = nullptr);
IMGUI_API bool KeyBinder(const char* label, ImGuiKeyChord* chord);
IMGUI_API bool CalendarPicker(const char* label, int* year, int* month, int* day);
IMGUI_API bool Roller(const char* label, const char* const* items, int count, int* index,
                      int visible_rows = 3, float width = 0.0f);
IMGUI_API bool NumberFloat(const char* label, float* v, float step = 1.0f, float v_min = 0.0f, float v_max = 0.0f, const char* fmt = "%.1f");
IMGUI_API bool NumberInt(const char* label, int* v, int step = 1, int v_min = 0, int v_max = 0);
IMGUI_API bool SliderFloat(const char* label, float* v, float v_min, float v_max, const char* fmt = "%.1f");
IMGUI_API bool SliderInt(const char* label, int* v, int v_min, int v_max, const char* fmt = "%d");
IMGUI_API bool DragFloat(const char* label, float* v, float v_speed = 1.0f, float v_min = 0.0f, float v_max = 0.0f, const char* fmt = "%.3f", ImGuiSliderFlags flags = 0);
IMGUI_API bool DragInt(const char* label, int* v, float v_speed = 1.0f, int v_min = 0, int v_max = 0, const char* fmt = "%d", ImGuiSliderFlags flags = 0);
IMGUI_API bool ColorEdit3(const char* label, float col[3], ImGuiColorEditFlags flags = 0);
IMGUI_API bool ColorEdit4(const char* label, float col[4], ImGuiColorEditFlags flags = 0);
IMGUI_API bool ColorPicker3(const char* label, float col[3], ImGuiColorEditFlags flags = 0);
IMGUI_API bool ColorPicker4(const char* label, float col[4], ImGuiColorEditFlags flags = 0, const float* ref_col = NULL);
```

- `Input*` 是 WinUI 的"上方 Header + 底部单线"样式(聚焦时底线变强调色)。
- `NumberFloat/NumberInt` 是 NumberBox: 左右各一个 `−` / `+` 图标按钮, 带 min/max 夹取。
- `DragFloat/DragInt` 不响应拖动: 按住拖动或方向键都不改值, 双击/Ctrl+单击进入文本编辑后才修改。
- `Slider*` 用 WinUI 的滑珠(常态半径 10, 按压放大)与 4px 轨道。
- 颜色系列在原生 ImGui 的颜色控件外面套 Fluent 留白与描边, 行为与原生一致。
- `SuggestBox` 输入时在下方弹出不区分大小写的子串匹配列表, 上/下键选择, 回车或点击采纳;
  采纳那一帧把完整建议写进 `buf` 并返回 `true`, 索引写进 `*selected`。`hint` 是空文本时的占位提示。
- `KeyBinder` 点击后进入"按下按键…"监听态, 再按任意键(可带 Ctrl/Shift/Alt/Super)完成绑定;
  Esc 取消, Backspace/Delete 清除。`chord` 写法与 ImGui 一致: `ImGuiMod_Ctrl | ImGuiKey_S`。
- `CalendarPicker` 点击字段展开月历弹层, 周一为一周起点, 今天带描边、选中日填强调色;
  选中某天时写回 `year/month/day` 并返回 `true`, 非法输入会被夹到合法范围。
- `Roller` 中间一行为当前项, 上下露出相邻行; 滚轮、拖动、点击相邻行与上下方向键都能切换,
  显示偏移带指数缓动。`visible_rows` 建议取奇数, `width <= 0` 时用 `CalcItemWidth()`。

## 容器与布局

```cpp
IMGUI_API bool BeginCard(const char* str_id);
IMGUI_API void EndCard();
IMGUI_API void Separator();
IMGUI_API void ProgressBar(float fraction, const ImVec2& size_arg = ImVec2(-1.0f, 0.0f), const char* label = nullptr);
IMGUI_API void ProgressRing(float size = 32.0f);
IMGUI_API void SmoothScrollY(float rate = 20.0f);
IMGUI_API bool FlowLayoutNext(float next_width, float spacing = 8.0f);

IMGUI_API bool BeginToolBar(const char* str_id, float height = 40.0f);
IMGUI_API void EndToolBar();
IMGUI_API bool ToolButton(const char* label, ImWchar glyph = 0, bool selected = false,
                          bool has_menu = false, const ImVec2& size = ImVec2(0, 0));
IMGUI_API void ToolBarSeparator();

IMGUI_API bool BeginStatusBar(const char* str_id, float height = 26.0f);
IMGUI_API void EndStatusBar();
IMGUI_API void StatusBarText(const char* text);
IMGUI_API void StatusBarTextRight(const char* text);
```

- `BeginCard` 画一张 `CardBackground` + 1px 描边 + 8px 圆角的 WinUI SettingsCard, 内部留统一内边距;
  返回 `true` 表示内容需要绘制(裁剪掉时仍会走 `EndCard`)。
- `ProgressRing` 是不确定进度圆环, **需要每帧调用**才能转起来。
- `SmoothScrollY` 把滚轮从"整格瞬移"(原生一格约 80px)改为指数逼近, 约 150ms 走完一格。
  窗口 flags 必须带 `ImGuiWindowFlags_NoScrollWithMouse`, 并在 `Begin/BeginChild` 之后调用:

  ```cpp
  ImGui::BeginChild("content", size, 0, ImGuiWindowFlags_NoScrollWithMouse);
  Fluent::SmoothScrollY();
  ```

  嵌套滚动区各自调用即可, 滚轮只交给鼠标下最内层的可滚动窗口。拖动滚动条、键盘翻页和
  程序调用的 `SetScrollY` 仍按原生方式生效, 并会中止正在进行的动画。`rate` 越大越快。
  它只接管纵向滚轮, `NoScrollWithMouse` 会连同横向滚轮一起关掉。

- `FlowLayoutNext` 在画完一个 item 之后调用: 下一个宽度为 `next_width` 的 item 还放得进当前行时
  自动 `SameLine` 并返回 `true`, 否则留在新行。即时模式没有"先量全部子项"的阶段, 所以调用方要
  自己传下一个控件的预估宽度(按钮可用 `CalcTextSize(label).x + 2 * ButtonPadX`); 第一个 item 不用调。
- `BeginToolBar` / `BeginStatusBar` 是固定高度的子窗口容器, 内部连续调用 `ToolButton` /
  `ToolBarSeparator` / `StatusBarText` 会自动横向排版。`ToolButton` 可带图标字形与下拉箭头,
  `has_menu` 只负责画箭头, 点击返回 `true` 后由调用方自己 `OpenPopup`。
- `StatusBarText` 左对齐连续排列, `StatusBarTextRight` 一般作为最后一个元素右对齐。

## 列表与导航

```cpp
IMGUI_API void BeginNavigationView(const char* id, float expanded_width = 240.0f);
IMGUI_API void EndNavigationView();
IMGUI_API void NavPaneTitle(const char* title);
IMGUI_API bool NavItem(const char* label, ImWchar glyph = 0, bool selected = false);
IMGUI_API void NavPaneFooter(int rows = 1);
IMGUI_API int  BreadcrumbBar(const char* str_id, const char* const* items, int count);

IMGUI_API bool BeginListBox(const char* label, const ImVec2& size = ImVec2(0.0f, 0.0f));
IMGUI_API void EndListBox();
IMGUI_API bool BeginTable(const char* str_id, int columns, ImGuiTableFlags flags = 0,
                          const ImVec2& outer_size = ImVec2(0.0f, 0.0f), float inner_width = 0.0f);
IMGUI_API void EndTable();
IMGUI_API bool TreeNode(const char* label);
IMGUI_API bool TreeNodeEx(const char* label, bool default_open);
IMGUI_API void TreePop();
IMGUI_API bool CollapsingHeader(const char* label, bool default_open = false);
IMGUI_API bool BeginTabBar(const char* str_id, ImGuiTabBarFlags flags = 0);
IMGUI_API void EndTabBar();
IMGUI_API bool BeginTabItem(const char* label, bool* p_open = NULL, ImGuiTabItemFlags flags = 0);
IMGUI_API void EndTabItem();
```

`BeginNavigationView` 是 WinUI `NavigationView(Left)`: 顶部自带汉堡按钮, 点击在"展开 / 紧凑(仅图标)"
之间切换并带动画; `NavPaneFooter(rows)` 预留 `rows` 行使后续条目贴底(设置项常用)。
要让它贴住窗口左边缘, 宿主窗口得先把 `ImGuiStyleVar_WindowPadding` 置 0(在 `ImGui::Begin` 之前压栈)。
右侧内容列若自带菜单栏, 子窗口需要 `ImGuiChildFlags_AlwaysUseWindowPadding`, 否则内边距会被清零。

`BeginTable` / `BeginTabBar` / 树形系列是对应原生控件的 Fluent 包装(单元格留白、行分隔线、
选中底色、展开箭头用图标字体), 参数语义与原生一致。

`BeginListBox` / `BeginTable` 的尺寸参数按 ImGui 惯例是像素。`BeginListBox` 的高度传 0 时按
Fluent Selectable 的行高给 5 行空间(ImGui 原生的"7.25 行文本"会放不下 5 个 Fluent 条目),
超过后由 ImGui 在右侧预留滚动条区域; 表格需要内部纵向滚动时传
`ImGuiTableFlags_ScrollY` 和固定高度(如 `ImVec2(0, Sc(rows * row_h))`), 滚动条占位同样由 ImGui 预留。
注意 `Sc()` 是库内部辅助; 宿主可用 `当前字号 / 基础字号` 自行换算逻辑尺寸。

`BreadcrumbBar` 画一行可点击的路径层级, 最后一项按"当前页"加粗, 返回被点击项的索引(没点返回 -1)。
总宽超过可用宽度且项数大于 3 时, 中间项折叠进省略号菜单。

## 菜单 / 提示

```cpp
IMGUI_API bool BeginMenuBar();            IMGUI_API void EndMenuBar();
IMGUI_API bool BeginMainMenuBar();        IMGUI_API void EndMainMenuBar();
IMGUI_API bool BeginMenu(const char* label, bool enabled = true);  IMGUI_API void EndMenu();
IMGUI_API bool MenuItem(const char* label, const char* shortcut = NULL, bool selected = false, bool enabled = true);
IMGUI_API bool MenuItem(const char* label, const char* shortcut, bool* p_selected, bool enabled = true);
IMGUI_API bool BeginPopup(const char* str_id, ImGuiWindowFlags flags = 0);
IMGUI_API bool BeginPopupContextItem(const char* str_id = NULL, ImGuiPopupFlags popup_flags = 1);
IMGUI_API void EndPopup();
IMGUI_API bool BeginTooltip();            IMGUI_API void EndTooltip();
IMGUI_API void Tooltip(const char* text);
```

`Tooltip(text)` 是一行式提示(自己管 `Begin/End`), 需要富内容时用 `BeginTooltip/EndTooltip`。

## 图表

```cpp
IMGUI_API void PlotLines(const char* label, const float* values, int values_count, int values_offset = 0,
                         const char* overlay_text = NULL, float scale_min = FLT_MAX, float scale_max = FLT_MAX,
                         ImVec2 graph_size = ImVec2(0.0f, 0.0f));
IMGUI_API void PlotHistogram(/* 同上 */);
IMGUI_API void LCDNumber(const char* label, double value, int digits = 8, int decimals = 1,
                         float height = 0.0f);
```

折线用强调色描边 + 半透明填充, 直方图用强调色柱体, 网格线走 `Divider` 令牌。

`LCDNumber` 以七段数码管样式显示数值, `digits` 是整数位数, `decimals` 是小数位数;
超出位数容量时显示一排横线表示溢出, 不会悄悄裁掉高位。纯显示控件, 不接收输入。

## 弹层: Toast / MessageBar / Dialog

### Toast(右下角气泡)

```cpp
enum class ToastVariant { Info, Success, Warning, Error };

IMGUI_API ImGuiID ShowToast(const char* title, const char* body = nullptr,
                            ToastVariant variant = ToastVariant::Info, float duration = 5.0f);
IMGUI_API ToastManager& Toasts();

class ToastManager {
    ImGuiID Show(...);                 // 同 ShowToast, 返回可用于 Dismiss 的 id
    void    Dismiss(ImGuiID id);       // id == 0 表示关闭全部
    void    Clear();                   // 不做淡出, 立即清空
    int     Count() const;             // 队列里的条数(含正在淡出的)
    void    SetMaxVisible(int n);      // 默认 4, 超限时最旧的先退出
    ImGuiID Render(const ImVec2& anchor = ImVec2(-16.0f, -16.0f));  // 返回本帧被点掉的条 id
    ImVector<ToastEntry> Items;        // 白盒: 测试与自定义绘制可读
};
```

- **每帧在所有窗口之后调一次 `Toasts().Render()`**, 它同时负责计时、淡入淡出与命中。
- `duration < 0` 表示常驻(只能手动 `Dismiss` 或点掉); 鼠标悬停在卡片上会暂停倒计时。
- `anchor` 语义: 负值 = 距工作区右/下边缘的留白; 正值 = 从工作区左上角起的绝对偏移。
- 卡片宽度取 `g_metrics.ToastWidth`(默认 360), 正文按卡片宽度自己断行(中文无空格也能折)。
- 弹层窗口**不能**带 `ImGuiWindowFlags_NoBringToFrontOnFocus`, 否则会被压到主窗口底下看不见
  (见 `getting-started.md` 的坑表)。

### MessageBar(贴边消息条)

```cpp
enum class MessageBarPosition {
    TopLeft, TopCenter, TopRight,
    CenterLeft, CenterRight,
    BottomLeft, BottomCenter, BottomRight
};

IMGUI_API ImGuiID ShowMessageBar(const char* title, const char* body = nullptr,
                                 ToastVariant variant = ToastVariant::Info,
                                 MessageBarPosition position = MessageBarPosition::TopCenter,
                                 float duration = 4.0f);
IMGUI_API MessageBarManager& MessageBars();

class MessageBarManager {
    ImGuiID Show(...);                 // 同 ShowMessageBar
    void    Dismiss(ImGuiID id);       // id == 0 表示关闭全部
    void    Clear();                   // 不做淡出, 立即清空
    int     Count() const;             // 队列里的条数(含正在淡出的)
    void    SetMaxVisible(int n);      // 默认 3, 超限时最旧的先退出
    ImGuiID Render(float top_inset = 0.0f);  // 返回本帧被点掉的条 id
    ImVector<MessageBarEntry> Items;   // 白盒: 测试与自定义绘制可读
};
```

与 Toast 共用 `ToastVariant` 和计时/淡入淡出模型, 但卡片贴着工作区边缘, 同一位置的条目自动堆叠,
默认最多同时保留 3 条(超限时最旧的先退出)。**每帧在 `ImGui::Render()` 之前调一次
`MessageBars().Render()`**; 自绘标题栏的宿主把 `TitleBarHeight()` 传给 `top_inset`,
上/中位置的条目会避开标题栏, 底部位置不受影响。鼠标悬停会暂停倒计时,
点关闭按钮或卡片返回该条目的 id。

### ContentDialog(模态对话框)

```cpp
enum class DialogButtons { Ok, OkCancel, YesNo, YesNoCancel };
enum class DialogResult  { None, Primary, Secondary, Close };

IMGUI_API void OpenDialog(const char* id);
IMGUI_API void CloseDialog(const char* id);
IMGUI_API bool IsDialogOpen(const char* id);
IMGUI_API bool BeginDialog(const char* id, const char* title, const ImVec2& size_arg = ImVec2(0, 0));
IMGUI_API void DialogFooter(DialogButtons buttons, const char* primary_label = nullptr,
                            const char* secondary_label = nullptr, const char* close_label = nullptr);
IMGUI_API DialogResult EndDialog();
IMGUI_API bool MessageDialog(const char* id, const char* title, const char* message,
                             DialogButtons buttons = DialogButtons::Ok, DialogResult* out_result = nullptr);
```

```cpp
if (Fluent::Button("删除")) Fluent::OpenDialog("del");
if (Fluent::BeginDialog("del", "删除文件")) {
    Fluent::TextBody("确定要删除这 3 个文件吗?");
    Fluent::DialogFooter(Fluent::DialogButtons::YesNoCancel);
}
if (Fluent::EndDialog() == Fluent::DialogResult::Primary) { /* 真的删 */ }
```

- `OpenDialog/CloseDialog` 只记录一次请求, 真正开合发生在 `BeginDialog/EndDialog` 里, 所以
  **同一帧内调用顺序无关**, 而关闭那一帧仍然可见并返回 `DialogResult::Close`。
- 对话框居中于工作区, 宽度取 `size_arg.x` 或 `g_metrics.DialogWidth`, 高度随内容自适应;
  默认按钮(Primary)吃回车, Esc 等同 Close/取消。
- `BeginDialog` 返回 `false` 时 `EndDialog()` 依然必须调用(它自己会判空)。
- 只要一段说明文字加标准按钮时用 `MessageDialog`, 结果从 `out_result` 拿。

## 标题栏

```cpp
IMGUI_API void  TitleBar(const TitleBarConfig& cfg, TitleBarEvents* out_events = nullptr);
IMGUI_API float TitleBarHeight();                       // 已乘窗口 DPI
IMGUI_API void  TitleBarSetMaximized(bool maximized);   // 非 Win32 后端需要自己同步
IMGUI_API bool  TitleBarIsMaximized();
IMGUI_API bool  TitleBarGetHits(TitleBarHits* out);     // 命中矩形, ImGui 坐标系

struct TitleBarConfig { const char* title; ImWchar icon; bool show_minimize, show_maximize, show_close; };
struct TitleBarEvents { bool minimize, toggle_maximize, close; };
```

Win32 接线在 `platform/win32_title_bar.h`:

```cpp
IMGUI_API bool Win32TitleBarInstall(HWND hwnd);   // 建窗后一次: 非客户区压成 0, 保留缩放/最大化样式
IMGUI_API bool Win32TitleBarWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam, LRESULT* out);
```

用法见 [getting-started.md 第 5 节](getting-started.md#5-自绘标题栏win32)。

## 设置持久化

```cpp
class Settings {
    void Clear();  bool Has(const char* key) const;
    const Entry* Find(const char* key) const;             // 白盒查询, 读不到返回 nullptr
    Entry*       FindOrCreate(const char* key);           // 不存在时插入 type = Type_None 的空条目
    void SetBool(const char* key, bool v);      void SetInt(const char* key, long long v);
    void SetFloat(const char* key, double v);   void SetString(const char* key, const char* v);
    bool          GetBool(const char* key, bool def = false) const;
    long long     GetInt(const char* key, long long def = 0) const;
    double        GetFloat(const char* key, double def = 0.0) const;
    const char*   GetString(const char* key, const char* def = "") const;
    bool Dirty() const;   void MarkClean();

    bool Parse(const char* json);                  // 替换当前内容
    int  ToJson(char* buf, size_t buf_size) const; // snprintf 协议: 返回需要的字节数(含 0)
    bool Load(const char* path);   bool Save(const char* path) const;

    static bool EnsureDirectoryForFile(const char* file_path);
    static int  DefaultPath(char* buf, size_t buf_size, const char* app_name,
                            const char* file_name = "settings.json");
    ImVector<Entry> Entries;   // 白盒: Entry{ key[64], type, b, i, f, s[160] }
};
```

- 读写标准 JSON 文本, 外部工具同样能编辑; 但只支持"一个对象、值都是标量", 遇到嵌套对象/数组、
  重复键、非法数字或尾随内容 `Parse()` **整份失败**(all-or-nothing, 不猜语义)。
- 容量: 键 63 字节, 字符串值 159 字节。`Set` 超长截断, `Parse` 超长整份失败。
- `DefaultPath` 只拼字符串不建目录(Win: `%APPDATA%\<app>\<file>`; 其它: `$XDG_CONFIG_HOME` 或 `~/.config`);
  拿不到配置目录时返回 0。`Save` 内部会逐级建目录。
- 类型不符时尽量安全转换(数字→bool 按 `!= 0`), 转不动就退回 `def`。

## 动画状态

悬停/按压/选中的中间值存在库内一张定长表里(`Detail::AnimationStore`), 有硬上限与空闲回收,
所以内存有界。对外只有两个调试入口:

```cpp
IMGUI_API int  AnimationStateCount();   // 当前存活通道数
IMGUI_API void ResetAnimationStates();  // 全部丢弃(销毁/重建 ImGui 上下文之间可选调用)
```

队列型状态(Toast / Dialog)不挂在这张表上, 而是存在条目自己身上 —— 表按"这一帧有没有被画到"回收,
队列条目却要在没画到的帧里继续计时, 两者语义不同。
