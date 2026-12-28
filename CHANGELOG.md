# 更新日志

遵循 [Keep a Changelog](https://keepachangelog.com/zh-CN/1.1.0/) 格式，版本号遵循
[语义化版本](https://semver.org/lang/zh-CN/)。本文件记录 `fluent` 库自身的发布历史。

目标 Dear ImGui 版本是 1.93.0(docking 分支, `IMGUI_VERSION_NUM = 19300`)，
默认由 CMake `FetchContent` 拉取上游 tag `v1.93.0-docking`。

## [未发布]

### 新增

- **19 组新控件(一个控件一个文件)**, 控件总数 38 → 57:
  - 反馈与提示: `InfoBar`(布局流内的常驻信息条, 支持严重级别/操作/关闭)、`TeachingTip`(指向目标控件的引导气泡)、
    `Toast`/`MessageBar` 扩展 `ShowEx(..., action_label, dedup_key)` 与 `Render(..., out_action)`:
    支持"撤销/查看"操作按钮、同 dedup key 复用条目并重置停留时间、可选自定义图标 `glyph`。
  - 按钮与选择: `DropDownButton`/`SplitButton`/`ToggleSplitButton`、`SelectorBar`、`RatingControl`(支持半星)、
    `PipsPager`、`RepeatButton`(长按连发, 可指定 delay/interval)。
  - 输入: `InputTextEx`/`InputTextMultilineEx`(校验状态底线、底部提示、字数计数、清除按钮、密码显隐)、
    `NumberFloat`/`NumberInt` 末尾可选的 `FieldStatus status, const char* message` 校验态、
    `Chip`/`ChipInput`(逗号/回车分词、Backspace 删最后一项)、`RangeSlider`/`RangeSliderInt`、`TimePicker`
    (时/分/秒 Roller 弹层)。
  - 容器与布局: `BeginExpander/EndExpander`(卡片式折叠面板, 标题/副标题/图标/旋转箭头)、
    `BeginSettingsCard/EndSettingsCard` + `SettingsCard` + `SettingsCardToggle`(声明式设置行, 右侧可放任意控件)、
    `Skeleton`/`SkeletonText`、`Splitter`(可拖动分隔条)、`CommandBar`(声明式自动溢出菜单)。
  - 列表与显示: `BeginListView/ListViewItem/ListViewVirtual`(多选、Ctrl/Shift 区间、Ctrl+A、键盘导航、
    ImGuiListClipper 虚拟化)、`Image`/`ImageButton`(圆角、Contain/Cover、占位)、`PersonPicture`(圆形头像/首字母/
    在线点)、`AnimatedIcon`(双状态图标交叉淡入+滑动)。
- **现有控件扩展**:
  - `Tabs`: `BeginTabItemDirty`(未保存圆点)、`TabBarAddButton`、`TabBarTrailingButton`、`TabItemRename`;
    重排与溢出下拉继续用 `ImGuiTabBarFlags_Reorderable` / `ImGuiTabBarFlags_TabListPopupButton`。
  - `MenuFlyout`: `MenuItemIcon`、`MenuItemToggle`、`MenuItemRadio`、`MenuSeparator`、`MenuHeader`;
    经 Fluent 包装的 `BeginMenu`/`BeginPopup`/`BeginPopupContextItem` 统一加 200 逻辑像素最小宽度,
    条目留白/行高同步放大, 短菜单不再被挤成一条窄条。
  - `Progress`: `ProgressBarIndeterminate`、`ProgressRingValue`。
  - `NavigationView`: `NavItemEx`(徽标/缩进/可展开箭头)、`BeginNavigationViewTop`/`NavTopItem`、`NavSearchBox`。
  - `TreeView`: `TreeNodeCheck`、`TreeNodeTriState`、`TreeNodeAction`、`TreeNodeBeginDragSource`/`TreeNodeAcceptDrop`;
    节点获得焦点后左右方向键折叠/展开。
  - `Table`: `TableRowTint`、`TableSelectableRow`、`TableCheckbox`(行首勾选列)、`TableState`(空/加载占位)、`Pagination`。
  - `Icon`: 补充 Edit/Share/Copy/Cut/Paste/Undo/Redo/Folder/Document/Clock/Picture/People/Lock/View/Hide/Star/
    Attach/Send/Download/Upload/Sync/Filter/Sort/Camera/Zoom 等常用码点。
- **演示程序**新增"新增控件"导航页(`--page=8`, KEY `nav-new`), 导航项增至 9 个; 主页计数更新。
- **测试**扩到 653 项: 覆盖全部新增控件的无渲染冒烟、InfoBar/SplitButton/ImageButton/ListView 多选与虚拟化、
  SelectorBar/RatingControl/RangeSlider/TimePicker、Toast/MessageBar 操作按钮与去重、InputTextEx 校验/
  清除/字数上限、Chips 分词、SettingsCard、CommandBar 溢出、TreeNode/Table 增强、PipsPager、RepeatButton、
  Splitter、TeachingTip 与 Tab 新建按钮等交互。

### 修复

- **Windows 拖动/缩放窗口时界面冻结**: 以前模态 move/size 循环阻塞主循环里的 `PeekMessage`，DX11 渲染不再推进。
  `examples/im_fluent_demo/main.cpp` 的窗口过程现在在 `WM_ENTERSIZEMOVE` 启动按显示器刷新率推算间隔的定时器
  (配合 `timeBeginPeriod(1)`), 在 `WM_TIMER`/`WM_SIZE`/`WM_PAINT` 里通过抽出的 `RenderFrame()` 主动渲染一帧;
  `WM_EXITSIZEMOVE`/`WM_DESTROY` 收尾。CMake 为 Windows 演示程序补链 `winmm`。
- **CommandBar 悬停高亮不透明**: `DrawCommandItem` 对已带 alpha 的 `SubtleHover/Pressed` 令牌用了覆盖式
  `WithAlpha(token, 1.0)`，悬停时按钮被纯白/纯黑填满、图标文字看不见；改为乘原有 alpha。
- **ListView 选中框套两层**: 去掉选中行自身的描边(只保留选底色+左侧强调条)，并让
  `DrawFocusRingAt` 仅在键盘/手柄导航(`io.NavVisible`)时绘制焦点环，鼠标点击不再出现外圈粗框。
- **时间/日期/建议框/TeachingTip 弹层点空白不关闭**: 这些 `NoFocusOnAppearing` 弹层在父窗口已聚焦时
  外部点击不会触发 ImGui 的焦点切换关闭；现在 popup 内显式检测外部点击并 `CloseCurrentPopup()`
  (忽略触发字段本身), TimePicker/CalendarPicker/SuggestBox/TeachingTip 都修复。
- **Tab 未保存圆点压字**: `BeginTabItemDirty` 在标签文字后固定预留 3 个空格的槽位(插在 `##` 之前,
  保持标签 ID 稳定), 圆点画在槽位中央, 不再贴到最后一个字上。
- **表格同一行文字高低不齐**: `TableSelectableRow` 提交全行 Selectable 后把第 0 列光标复原到单元格
  顶部, 否则第 0 列正文被挤到下一行而第 1/2 列还在行首; `TableRowTint` 与各列文本现在同一基线。
- **“复”等汉字显示偏窄**: `LoadFonts()` 加载 Noto Sans CJK 的 `.ttc` 合集时没有指定 `FontNo`, ImGui 默认
  取到 face 0(日文 JP face), 其中“复”等字形墨迹明显偏窄(混在中文里像被压扁)。现在对 Noto CJK 合集显式选择
  简体中文 face(SC, `FontNo=2`), 常规/粗体合并与中文字体兜底主字体三处都处理; 修复后“复”与“文/选/制”等
  字同宽。

### 变更

- **构建目录统一**: 所有构建产物归到 `build/` 的子目录: `build/win`(Windows)、`build/linux`
  (Linux Release)、`build/linux-debug`(Linux Debug); 根目录不再并列放 `build`/`build-linux*`
  (它们本来也都被 `.gitignore` 忽略)。新增 `cmake/mingw-w64-toolchain.cmake` 供 Linux 上用 MinGW
  交叉编译 Windows 演示程序; README/docs/CI/`tools/visual_lib.ps1` 的默认路径同步更新。

### 新增

- **跨平台演示程序**: `im_fluent_demo` 新增非 Windows 的 SDL2 + OpenGL 3 后端
  (`examples/im_fluent_demo/main_sdl.cpp`), CMake 按平台自动选择 Win32 + DX11 或 SDL2 + OpenGL 3;
  命令行参数、页面与探针行为保持一致, 自绘标题栏通过 `SDL_SetWindowHitTest` 接回拖动/缩放命中。
  Linux CI 增加 `libsdl2-dev` 安装与演示程序编译。
- **“全部控件”导航页**(`--page=7`): 新增 `examples/im_fluent_demo/page_all_controls.cpp`,
  把文字层级、按钮/图标按钮/切换按钮、复选/单选/开关/徽标、单行/多行/密码/只读输入、
  InputInt/Float/Double、NumberBox、Drag、Slider、ColorEdit/ColorPicker、Combo/BeginComboEx、
  MultiSelectComboBox、SuggestBox、KeyBinder、CalendarPicker、Roller、ListBox/Selectable、
  Tree/CollapsingHeader、Table、TabBar、Plot、LCDNumber、FlowLayout、ToolBar、BreadcrumbBar、
  StatusBar、Menu/Popup/Tooltip、Progress、Toast、MessageBar、Dialog 各摆至少一次;
  同时补齐此前未在演示中出现的 API(如 `PushText/PopText`、`ColoredText`、`TextDisplay`、
  `InputInt/InputDouble`、`ColorPicker4`、`BeginComboEx`、`BeginPopup/BeginPopupContextItem`、
  `BeginTooltip`、`CloseDialog/IsDialogOpen`、MessageBar/Toast 的 `Clear/SetMaxVisible/Show`)。
  主页也补了介绍与页面入口, 新增 `nav-all`、`all-*` 探针 KEY。

### 修复

- **Linux 下图标显示为 `?` 方框**: `AutoIconFont()` 在非 Windows 上原先只认 `FLUENT_FONT_ICONS`
  环境变量, 即使系统已装有 `SegoeIcons.ttf` / `segmdl2.ttf` 也找不到, 控件便把私有区码点当普通
  文本渲染成缺字 '?'。现在 Linux 会自动探测 `WindowsFonts`、`/usr/local/share/fonts`、用户目录与
  Wine 前缀等常见位置(环境变量仍优先)。另外新增 `Detail::DrawIconGlyph` 统一图标绘制: 字体里没有
  该码点时退化为矢量图形(箭头、加号、对勾、搜索、设置、保存、删除、警告、信息、日历等),
  图标缺失时不再出现 '?' 乱码; 回归测试增至 550 项。
- **高 DPI 下标题栏/工具栏图标过大**: ImGui 1.93 的 `PushFont(font, size)` 会再乘
  `style.FontScaleDpi`, 而标题栏的最小化/最大化/关闭、应用图标和工具栏图标之前又把
  `vp->DpiScale` / `Sc()` 后的尺寸传了进去, 等于重复缩放(2× 屏上图标变成 4× 物理像素)。
  现在统一传逻辑基准字号, 矢量退化路径也按当前全局字体缩放换算; 2.5× 环境实测标题栏与
  工具栏图标恢复为 WinUI 比例。
- **高 DPI 下控件过窄、文字显得过大、内部滚动区没有空间**: 演示程序里大量
  `PushItemWidth` / `ImVec2` / `ItemSpacing` 写死像素, 在 2.5× 屏上控件比 40px 的字体还窄,
  输入框、ColorEdit、ComboBox 弹层、ListBox 和 `all_menubar_host` 都被挤出内部滚动条甚至裁字。
  新增 `DemoSc()` 统一按当前字体缩放换算这些尺寸; “全部控件”页的 ListBox 给足空间, 表格改用
  `ImGuiTableFlags_ScrollY` 演示内部纵向滚动, 菜单示例子窗口改 `AutoResizeY` 不再出现内部滚动条。
  `Fluent::BeginListBox` 的自动高度也改按 Fluent Selectable 行高给 5 行(原先按 7.25 行文本估算,
  5 个条目就会溢出), 超过 5 行才出现滚动条。
- **日历 / 建议框弹层多了一条 ImGui 标题栏和缩放手柄**: `calendar_picker.cpp` /
  `suggest_box.cpp` 直接调 `ImGui::BeginPopupEx` 时漏传 `NoTitleBar` / `NoResize`
  (1.93 的 `BeginPopupEx` 不像 `BeginPopup` 那样自动补)。日历弹层顶部因此多出一个折叠箭头并
  白白占用约一行高度, 6 周月份溢出出滚动条, 网格没有空间; 建议框弹层也有同样的箭头和右下角
  缩放三角。两处已补上标志, 日历固定高度可完整放下 6 行网格, 弹层不再可缩放。
- **ToolBar / IconButton 图标仍偏大**: 这两处的图标字号之前额外乘了 1.5, 而 Segoe Fluent Icons
  的字形墨迹接近整个 em, 24 逻辑像素的图标会撑出 ToolButton 的 16 逻辑像素槽位, 显得比标签
  “新建/保存/刷新” 大一圈。改为按 `g_metrics.IconSize` 的逻辑尺寸取字号, 工具栏与图标按钮
  恢复 WinUI 比例。

## [0.3.0] - 2026-12-27

### 新增

- **跨平台字体加载**: 新增 `FontConfig` 与 `LoadFonts(const FontConfig&)`, 默认按平台探测系统字体
  (Windows Segoe/微软雅黑/图标; Linux DejaVu/Noto + Noto CJK/文泉驿; macOS 系统字体), 并支持
  `FLUENT_FONT` / `FLUENT_FONT_BOLD` / `FLUENT_FONT_CJK` / `FLUENT_FONT_ICONS` 环境变量与
  显式路径覆盖。修复了旧实现固定 `SizePixels=0` 导致 headless `Fonts->Build()` 断言的问题,
  并在切换 ImGui 上下文时丢弃失效的字体指针。
- **主题配色同步 API** `SyncStyleFromPalette()`: 宿主改完 `g_palette` 后可把派生配色重新同步到
  `ImGuiStyle.Colors`; 父模板 `App/app_ui.cpp` 已接入并改用 `Fluent::Button` / `Fluent::ToggleSwitch`。
- **Linux CI**: GitHub Actions 增加 `ubuntu-latest` 的库构建 + ctest job。
- **回归测试**扩到 549 项: 文字断行(空行/长英文/长词/截断 UTF-8/max_out)、Toast 空标题与 UTF-8 截断、
  TabBar 样式栈平衡、`PreLabel` 隐藏 `##`、主题同步、Separator 几何、SliderInt 精度与 Ctrl+点击编辑、
  NumberBox 失焦提交、键盘导航激活、Dialog 残留关闭请求/输入中回车保护、字体自动探测。

### 修复

- **Toast/MessageBar 卡死与越界**: `WrapTextLines()` 对空行(`\n\n`/行首 `\n`)死循环、长英文不换行、
  溢出单元不回退; UTF-8 被按字节截断时越界读; 绘制行数超出 `tl[8]`/`bl[16]`; 空标题读未初始化指针;
  两个队列管理器在 ImGui 上下文切换后残留旧条目。
- **TabBar 样式变量泄漏**: `BeginTabBar()` 返回 false 时未弹出已压入的 3 个 style var。
- **NumberBox 失焦丢值**: 去掉 `EnterReturnsTrue`, 编辑中/失焦时都写回值; 步进按钮支持键盘激活。
- **Separator 不可见**: `Dummy(-1)` 不会解析负宽度, 改用 `CalcItemSize(-1, ...)`。
- **键盘导航失效**: Button/CheckBox/RadioButton/ToggleSwitch/Selectable/Tree/NavPane/ToolBar/Breadcrumb/
  KeyBinder/Calendar/DayCell 等改用 `InvisibleButton` 返回值, 支持 Enter/Space 激活。
- **Dialog**: 捕获 Begin 前活动输入项与对话框内子弹层状态, 输入框里回车/Esc 不再误关对话框;
  未打开时的 `CloseDialog` 不再留存并误杀下一次打开; 上下文切换自动清空状态。
- **KeyBinder**: 点击别处/窗口失焦立即取消监听, 避免继续截获其他输入框的按键。
- **Roller**: 状态键改用 `Mix2(id, n)`, 同窗口多个实例不再共享拖拽/动画; 聚焦时抢占 Up/Down。
- **Slider**: `SliderInt` 不再经由 `float` 转换丢精度/UB; 增加方向键/PageUp/PageDown/Home/End 与
  Ctrl+点击行内输入; `PreLabel` 不再把 `##` 后的隐藏 ID 画出来。
- **其它**: ToggleSwitch 宽度取 on/off 文本最大值且判空、LCDNumber 小数位容量、SuggestBox 采纳后
  可再次点击展开、ToolBarSeparator 计数器重置、FlowLayout 使用 `WorkRect`、Button 文本裁剪、
  Text 不再受 512 字节缓冲限制、CalendarPicker 年份上限 9999、Table 行底色条件、ColorEdit
  空闲时不再每帧做格式化、动画表改为哈希查表(O(1))、修复 `Settings` 的尾随内容/重复键/非法数字
  校验以及 `ToJson` 转义缓冲可能截断的问题。

## [0.2.0] - 2026-10-21

### 新增

- **对齐 ELAWidgetTools 的 11 组控件**(一个控件一个文件):
  - 导航与布局: `BreadcrumbBar`(超宽时中间项折叠进省略号菜单)、`FlowLayoutNext`(流式换行)、
    `BeginToolBar/ToolButton/ToolBarSeparator`、`BeginStatusBar/StatusBarText/StatusBarTextRight`。
  - 选择与输入: `MultiSelectComboBox`(复选列表、不关弹层)、`SuggestBox`(子串匹配建议、
    上/下/回车采纳)、`KeyBinder`(单快捷键绑定, Esc 取消)、`CalendarPicker`(周一开头的月历弹层)、
    `Roller`(滚轮/拖动/点击/方向键切换, 指数缓动)。
  - 显示与弹层: `LCDNumber`(七段数码管, 溢出显示横线)、`MessageBar`(八方向贴边消息条队列,
    支持堆叠、悬停暂停、`top_inset` 避开自绘标题栏)。
- **演示程序新增"扩展"页**(`--page=6`), 集中展示上述控件; 新增 KEY `nav-extended`、
  `msgbar-show`、`calendar-open`、`tool-refresh`(共 17 个)。
- **命令行 `--scroll=N`**: 启动后把内容列滚到指定偏移, 便于截取折叠线以下的区域。
- **headless 测试**扩到 447 项, 新增 MessageBar 的自动消失、八方向、限流、`Dismiss(0)` 与
  draw data 层级测试。

## [0.1.2] - 2026-10-21

### 新增

- **滚轮平滑滚动** `Fluent::SmoothScrollY()`: 原生 ImGui 每格滚轮把偏移直接挪 5 行(约 80px),
  高刷新率下看起来像掉帧。现在滚轮先累加到目标偏移, 当前偏移每帧指数逼近(约 150ms 走完一格);
  嵌套滚动区只让最内层响应, 拖动滚动条/键盘翻页/程序化 `SetScrollY` 会中止动画并接管。
  窗口需带 `ImGuiWindowFlags_NoScrollWithMouse`; 演示程序的内容列与导航栏已接入。

### 变更

- **演示程序拆分为多文件**: `examples/im_fluent_demo/main.cpp` 原先 900 多行, 现在 `main.cpp` 只留
  Win32 / D3D11 / ImGui 后端, 界面按导航页拆到 `page_*.cpp`, 共享状态与探针分别在 `demo.h` /
  `demo_probe.cpp`。命令行、KEY 与视觉输出保持不变。
- **数值框只能通过编辑改值**: `DragFloat/DragInt` 不再响应按住拖动和方向键微调,
  只有双击 / Ctrl+单击进入文本编辑后才修改数值; 新增一项 headless 回归测试。

## [0.1.1] - 2026-10-21

### 修复

- **可编辑数值的编辑态对齐**: 拖动条(DragFloat/DragInt)与颜色编辑(ColorEdit3/4)的数值在静止时居中,
  双击进入临时输入框后却跳到最左侧。现在编辑期间按实际文本量动态调整 `FramePadding.x`,
  让临时输入框里的文本仍落在原来的居中位置, 输入过程中也不漂移; 新增两项 headless 回归测试。
- **窗口四角是直角**: 自绘标题栏用 `WM_NCCALCSIZE` 把客户区铺满整个窗口后, DWM 不再按系统边框
  自动切圆角, 窗口四角只剩方形填充。安装标题栏时显式调用
  `DwmSetWindowAttribute(hwnd, DWMWA_WINDOW_CORNER_PREFERENCE, DWMWCP_ROUND)`,
  并链接 `dwmapi`; Win10 上调用失败但无害。

## [0.1.0] - 2026-10-20

首个公开版本。

### 新增

- **Fluent 主题** `Fluent::ApplyTheme(dark)`: WinUI 3 色彩令牌(强调色、卡片、文本、描边)、
  32px 控件高度、4px 圆角等度量，同时改写原生 ImGui 控件的观感。
- **字体加载** `Fluent::LoadFonts()`: 自动探测 Segoe UI Variable / 微软雅黑 / Segoe Fluent Icons，
  失败返回 `false` 而不 assert，界面退化为默认字体。
- **27 组控件**(一个控件一个文件, 位于 `widgets/`): 按钮/文本框/下拉/复选框/开关/滑块/进度条/
  导航/选项卡/卡片/列表/表格/图表等, 交互语义保持 ImGui 惯例(触发时返回 `true`)。
- **Toast 通知队列** `Fluent::ShowToast()` / `Toasts().Render()`: 四种变体、自动断行(中文无空格也能折)、
  淡入淡出、悬停暂停倒计时、`SetMaxVisible` 限流、点卡片或叉关闭。
- **ContentDialog 模态对话框** `OpenDialog/BeginDialog/DialogFooter/EndDialog` 与一步式 `MessageDialog`:
  居中于工作区、高度随内容自适应、默认按钮吃回车、Esc 当取消。
- **JSON 设置持久化** `Fluent::Settings`: 扁平标量 JSON, `Parse` 全有或全无, `Save` 自动逐级建目录,
  `DefaultPath()` 走 `%APPDATA%` / `$XDG_CONFIG_HOME`, 返回协议按 snprintf 风格。
- **自绘标题栏** `Fluent::TitleBar()`(纯 ImGui 绘制, 不碰平台头文件)+ `platform/win32_title_bar.*`
  (把非客户区压成 0 但保留 `WS_THICKFRAME/WS_MINIMIZEBOX/WS_MAXIMIZEBOX`, 于是缩放、贴边吸附、
  任务栏预览、Win11 圆角阴影都还在)。
- **动画状态回收**: 悬停/按压/选中的中间值从 `ImGui::GetStateStorage()` 换成库内定长表
  `Detail::AnimationStore`(上限 512 通道、空闲 2 秒回收、最多每 0.5 秒扫一次、满了按 LRU 挤掉),
  内存有界; 换 ImGui 上下文时整表作废, 除指针比对外额外用"时间倒退"作信号(销毁后重建很可能拿回同一块内存)。
  调试入口 `AnimationStateCount()` / `ResetAnimationStates()`。
- **独立 CMake 工程**: 仓库根即库根, `add_subdirectory` 后链接 `fluent::fluent` 即可。
  imgui 目标按四档解析: 已有 target → `FLUENT_IMGUI_ROOT` 源码树 → `FetchContent`
  (默认 tag `v1.93.0-docking`, 可改 `FLUENT_IMGUI_FETCH_URL`/`_TAG`/`_SHALLOW` 或关掉 `FLUENT_IMGUI_FETCH`)
  → `FATAL_ERROR`。新增开关 `FLUENT_BUILD_DEMO` / `FLUENT_BUILD_TESTS`。
- **演示程序** `examples/im_fluent_demo`: 6 个页面、明暗主题切换、标题栏、Toast、对话框；
  支持脚本模式 `--page/--theme/--size/--pos/--exit-after/--no-ini/--frozen/--hover=KEY/--click=KEY/--probe-list`,
  13 个控件 KEY, 鼠标事件注入 ImGui 队列而非系统输入。
- **headless 单元测试** `tests/fluent_tests.cpp`(409 项断言, 无窗口无 GPU, 挂 `ctest`): 主题令牌实测取值、
  样式接线、颜色/ID 辅助、Settings 的内存/JSON/落盘/拒绝坏输入、动画表收敛与回收、全部控件多帧冒烟、
  Toast 队列计时与限流、Toast 的 draw data 层级、Dialog 开关时机。
- **三个 PowerShell 视觉回归工具** `tools/capture_visuals.ps1`(8 个基线用例)、
  `tools/compare_visuals.ps1`(像素比对 + 差异标注图 + 门禁阈值)、
  `tools/interaction_smoke.ps1`(8 个交互用例, 含两个元用例)。抓图只用
  `PrintWindow(PW_RENDERFULLCONTENT)`, 不抢焦点不动光标。
- **发布配套**: `.github/workflows/ci.yml`(windows-latest: configure + build + ctest)、
  `.gitignore`(构建产物与截图目录)、`.gitattributes`(强制 `.bat` 用 CRLF)、
  README 截图 `docs/assets/demo-home.png`。
- **中文文档**: `README.md`、`docs/zh-CN/getting-started.md`、`api-overview.md`、`demo.md`、
  本文件、`LICENSE`、`NOTICE.md`。

### 变更

- **仓库根就是库根**: 演示程序从上游 Dear ImGui 的 `examples/` 移到本仓库 `examples/im_fluent_demo/`;
  文档与工具里的路径全部改成相对仓库根。拿不到本地 imgui 源码时自动 FetchContent 兜底,
  外部工程不再需要先准备一份 imgui 树。
- 枚举全部 `enum class` 化(`ButtonVariant` / `TextVariant` / `ToastVariant` / `DialogButtons` /
  `DialogResult`), 图标字形集中到 `fluent_icons.h` 的 `Fluent::Icon::` 常量表。
- 一个控件一个文件: `widgets/<控件>.h/.cpp` 共 27 组, `im_fluent.h` 只做汇总包含。
- 视觉回归的默认像素容差从 8 降到 2: 容差 8 会把 WinUI 真实的悬停高亮(只有几个色阶的差)当噪声吃掉。

### 修复

- **Toast 气泡看不见**: 卡片窗口带了 `ImGuiWindowFlags_NoBringToFrontOnFocus`, 而这个标记在 ImGui 里是
  建窗口时 `push_front` 到 `g.Windows`, `g.Windows` 又是从后往前画的 —— 气泡被压到主窗口底下,
  队列有内容、顶点也生成了, 屏幕上却一个像素都没有。去掉该标记(不抢键盘焦点靠 `NoFocusOnAppearing`),
  并加了 `toast layering` 单测守住这条不变量。
- **脚本点击落空**: 演示程序的控件矩形只在第一帧量一次, 而卡片入场动画会把版面往下推上百像素,
  于是注入的点击打在空白处(现象是"退出码 0、画面几乎没变")。改成每帧重量。
- MSVC 下库与测试统一加 `/utf-8`, 避免中文字面量按本地代码页解读; 另加 `_CRT_SECURE_NO_WARNINGS`
  (`getenv`/`fopen`/`strcat` 是标准 C, MSVC 却给它们发 C4996), 现在两种编译器零警告构建。
- `capture_visuals.ps1 -Cases a,b`: 经 `powershell -File` 传进来时逗号串不会自动拆成数组,
  脚本自己按逗号拆, 用例名里带逗号也不再误判。
- `tools/visual_lib.ps1` 找不到固定路径里的 exe 时会兜底递归搜一次 `build/`, 多配置生成器(VS)
  的 `Release/` 子目录布局也能直接跑三个工具。
