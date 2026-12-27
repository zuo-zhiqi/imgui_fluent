# 演示程序与视觉回归

演示程序 `examples/im_fluent_demo` 是完整窗口应用: Windows 上走 Win32 + DirectX 11, Linux/macOS 上走
SDL2 + OpenGL 3(界面代码与命令行完全共用), 一页不落地展示库里每个控件。
它同时是一台**可被脚本驱动的测试台**: 命令行能把程序钉在某个页面/主题/尺寸上, 能把鼠标注入到某个
指定控件上, 能合成一次点击, 也能跑够时间自己退出 —— 全部不碰系统光标。

配套的三个 PowerShell 工具在 `tools/`, 就是靠这套命令行做视觉回归(目前只支持 Windows)。

## 1. 编译与运行

```powershell
# 在仓库根目录执行, MinGW
cmake -S . -B build/win -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release -DFLUENT_BUILD_DEMO=ON
cmake --build build/win -j 8
build/win/im_fluent_demo/im_fluent_demo.exe

# MSVC(不用 CMake 的话; 该脚本假设本仓库位于一份 Dear ImGui 源码树内)
cd examples/im_fluent_demo
build_msvc.bat          # 需要 "x64 Native Tools Command Prompt for VS"
```

Linux / macOS:

```bash
# Ubuntu/Debian: sudo apt install libsdl2-dev libgl1-mesa-dev
cmake -S . -B build/linux -G Ninja -DCMAKE_BUILD_TYPE=Release -DFLUENT_BUILD_DEMO=ON
cmake --build build/linux -j 8
build/linux/im_fluent_demo/im_fluent_demo
```

Linux 下 `--size` / `--pos` 使用 SDL 窗口坐标(逻辑点); 其余参数(页面/主题/探针/自动退出)含义不变。

父目录里没有 Dear ImGui 源码时, CMake 会自动 FetchContent 拉取 `v1.93.0-docking`(需要网络)。

调试建议再编一份 **Debug 版**(`-DCMAKE_BUILD_TYPE=Debug`): Release 带 `NDEBUG`, ImGui 的
`IM_ASSERT` 会被编掉; 而且 MinGW 下别给链接器加 `-mwindows`, 否则 stdout/stderr 看不见。

### 文件布局

`main.cpp` / `main_sdl.cpp` 只留平台后端(Win32+D3D11 或 SDL2+OpenGL3 的窗口/设备/ImGui 初始化/主循环),
界面按职责分文件:

| 文件 | 内容 |
| --- | --- |
| `main.cpp` | 命令行入口、D3D 辅助、WndProc、主循环 |
| `main_sdl.cpp` | 非 Windows 后端: SDL2 窗口、OpenGL 3 上下文、标题栏命中测试、主循环 |
| `demo.h` | 跨文件共享的 `DemoOptions` / `DemoState` / 页面入口声明 |
| `demo_options.cpp` | 命令行解析 |
| `demo_probe.cpp` | KEY 登记表、`DemoMark`、鼠标事件注入 |
| `demo_ui.cpp` | 标题栏、导航栏、内容列、菜单栏、页面分发、对话框、Toast |
| `demo_cards.cpp` | 多页复用的外观卡片与选择卡片 |
| `page_home.cpp` / `page_components.cpp` / `page_input.cpp` / `page_views.cpp` / `page_settings.cpp` / `page_notifications.cpp` / `page_extended.cpp` / `page_all_controls.cpp` / `page_new_controls.cpp` | 每个导航页一个文件 |

控件的状态都放在 `DemoState g_demo` 里(定义在 `demo_ui.cpp`), 所以页面之间切换不会丢值;
要加一个页面就往 `demo.h` 加一个入口声明、新建 `page_xxx.cpp`, 再在 `demo_ui.cpp` 的 `switch` 里接上。

## 2. 页面

| `--page` | 导航项 | 内容 |
| --- | --- | --- |
| 0 | 主页 | 页标题 + 外观卡片(深色模式开关、音量/不透明度滑块、应用主题下拉) |
| 1 | 组件 | 按钮四种变体 / 图标按钮 / 徽标 / 复选 / 单选 / 开关 / 进度条 / 进度环 |
| 2 | 输入 | 文本框、多行、NumberBox、滑块、可编辑数值、颜色编辑 |
| 3 | 视图 | 列表(默认 5 行, 超出可滚动)、树、选项卡、表格、图表 |
| 4 | 设置 | 外观卡片 + 选择控件卡片(与 0/1 复用同一批控件) |
| 5 | 通知与设置 | Toast 队列、ContentDialog、JSON 存盘 |
| 6 | 扩展 | 面包屑、工具栏、多选下拉、建议框、快捷键绑定、日期选择、Roller、LCD、流式布局、MessageBar、状态栏 |
| 7 | 全部控件 | 全部控件总览: 文字层级、按钮变体、选择、文本/数值/颜色输入、组合框与高级输入、列表/树、表格(带 `ScrollY` 内部纵向滚动)/选项卡/图表/LCD、工具栏/面包屑/状态栏/流式布局、菜单/弹层/提示、进度与 Toast/MessageBar/Dialog |
| 8 | 新增控件 | InfoBar、TeachingTip、带操作 Toast/MessageBar、SplitButton/DropDownButton、SelectorBar、RatingControl、PipsPager、InputTextEx 校验态、ChipInput、RangeSlider、TimePicker、ListView 多选、Expander、SettingsCard、AnimatedIcon、PersonPicture、Image、Skeleton、NavSearchBox、Tabs 增强、TreeView 增强、Table 增强、Pagination、Splitter、CommandBar |

`--page=N` 会把导航页钉死(脚本模式下点导航也不会跳页), 保证"同一命令同一画面"。

![扩展页(深色, --page=6 --theme=dark)](../assets/demo-extended.png)

## 3. 命令行

| 参数 | 含义 |
| --- | --- |
| `--page=N` | 启动时停在哪个导航页, 见上表 |
| `--theme=dark\|light` | 主题(不给就用默认深色) |
| `--size=WxH` | 窗口**外框**物理像素尺寸, 例如 `--size=1100x760`(注意是小写 `x`, 不是逗号) |
| `--pos=X,Y` | 窗口左上角屏幕坐标, 例如 `--pos=40,40` |
| `--exit-after=SEC` | 跑够秒数自己退出, 给脚本兜底用, 不留孤儿进程 |
| `--no-ini` | 不读写 `imgui.ini`, 否则窗口位置会被上次会话污染, 基线不可复现 |
| `--frozen` | 冻住演示程序自己推进的动画(自动进度条、图表相位), 让截图可复现 |
| `--hover=KEY` | 把鼠标注入到某个控件上(只进 ImGui 事件队列, **不动真实光标**) |
| `--click=KEY` | 在那个控件上合成一次按下/抬起 |
| `--scroll=N` | 启动后把内容列滚到偏移 `N`(逻辑像素), 用于截取页面下半部分 |
| `--probe-list` | 打印所有可用 KEY 后退出 |

参数全是 `--名字=值`, `KEY` 是纯 ASCII 的稳定标识符, 与界面上的中文标签无关, 所以命令行不需要
处理编码问题。`--hover` 与 `--click` 只能指向同一个控件。

**退出码**: `0` 正常 · `1` 图形初始化失败(Windows: D3D11 / 非 Windows: SDL2 + OpenGL) ·
`2` 命令行参数不认识 · `3` 指定的控件在当前页面上不存在。

## 4. 控件标识符(KEY)

`--probe-list` 打印当前可用的 24 个 KEY:

| KEY | 界面上的控件 | 在哪个页面能看到 |
| --- | --- | --- |
| `nav-components` | 导航: 组件 | 所有页(左侧导航栏) |
| `nav-views` | 导航: 视图 | 所有页 |
| `nav-extended` | 导航: 扩展 | 所有页 |
| `nav-all` | 导航: 全部控件 | 所有页 |
| `nav-new` | 导航: 新增控件 | 所有页 |
| `nav-notifications` | 导航: 通知与设置 | 所有页 |
| `nav-settings` | 导航: 设置 | 所有页 |
| `switch-dark` | 外观: 深色模式开关 | 0、4 |
| `combo-theme` | 外观: 应用主题下拉 | 0、4 |
| `btn-standard` | 按钮: 标准按钮 | 1 |
| `btn-accent` | 按钮: 强调按钮 | 1 |
| `check-auto-update` | 选择: 开机自动启动 | 1、4 |
| `toast-normal` | 通知: 普通按钮 | 5 |
| `toast-error` | 通知: 错误按钮 | 5 |
| `dialog-open` | 对话框: 是 / 否 / 取消 | 5 |
| `settings-save` | 设置: 保存外观页的当前值 | 5 |
| `msgbar-show` | 扩展: 顶部成功消息条 | 6 |
| `calendar-open` | 扩展: 日期选择框 | 6 |
| `tool-refresh` | 扩展: 工具栏刷新按钮 | 6 |
| `all-btn` | 全部控件: 标准按钮 | 7 |
| `all-checkbox` | 全部控件: 复选框 | 7 |
| `all-toast` | 全部控件: Toast 按钮区 | 7 |
| `all-popup` | 全部控件: 弹出菜单按钮 | 7 |
| `all-dialog-open` | 全部控件: 是/否 对话框按钮 | 7 |

用法示例:

```powershell
build/win/im_fluent_demo/im_fluent_demo.exe --page=5 --click=toast-normal --exit-after=2
```

### 注入是怎么做的

`DrawFluentDemo()` 每帧重画时对目标控件调一次 `DemoMark("key")`(散落在 `demo_ui.cpp` 与各
`page_*.cpp` 里), 记下它的 `GetItemRectMin()/Max()`; `demo_probe.cpp` 的 `ProbeInject()` 在
`ImGui_ImplWin32_NewFrame()` 之后、`ImGui::NewFrame()` 之前调 `io.AddMousePosEvent()` /
`io.AddMouseButtonEvent()` 把事件塞进 ImGui 队列。

两个关键细节:

- **矩形每帧重新量**。卡片入场动画会把版面往下推上百像素, 只在第一帧记一次的话注入的点击会落到
  空白处 —— 复选框、通知、对话框按钮全都点不到, 而且现象是"退出码 0, 画面几乎没变", 很不容易怀疑到自己头上。
- **按下/抬起之间留了 8 帧悬停**。先让 hover 动画走完再按, 否则截到的是中间态; 按下保持 4 帧再抬起,
  抬起时控件仍被悬停, `IsItemClicked` 才会触发。

要加一个新 KEY: 在 `demo_probe.cpp` 的 `kProbeKeys[]` 里登记(给 `--probe-list` 用), 并在控件所在的
`page_*.cpp` 或 `demo_cards.cpp` 里紧跟目标控件之后调一次 `DemoMark("key")`。控件本身必须已经用
`InvisibleButton` 或 ImGui 交互控件占了一个 item, 否则 `GetItemRect*` 量到的是上一个 item。

## 5. 三个工具

都在 `tools/`, 共用 `visual_lib.ps1`(Win32 声明、像素比对、启动演示程序的公共参数)。
PowerShell 5.1 即可运行, 不需要 PS7。

### `capture_visuals.ps1` — 采基线

```powershell
powershell -File tools/capture_visuals.ps1 -OutDir .\baseline
```

按固定用例表(主页深/浅、组件、输入、视图、设置深/浅、通知、扩展)各出一张 `<名字>.png`, 尺寸 1100x760。
只要其中几张就加 `-Cases home_dark,home_light`(逗号分隔)。
全部带 `--no-ini --frozen --pos=40,40 --size=…`, 所以同一份代码跑两次逐像素相同。

### `compare_visuals.ps1` — 比两张图

```powershell
# 回归门禁: 差异必须 <= 0.1%
powershell -File tools/compare_visuals.ps1 -A .\baseline\home_dark.png -B .\new\home_dark.png -MaxDiffPercent 0.1

# 反向断言: 这两张必须明显不同(比如换了主题)
powershell -File tools/compare_visuals.ps1 -A .\new\home_dark.png -B .\new\home_light.png -MustDiffer -MinDiffPercent 50 -Diff .\new\theme_diff.png
```

输出 `差异像素 N / T = P%` 加一行判定, 退出码 `0` 通过 / `1` 不通过 / `2` 参数或文件问题。
`-Diff` 会另存一张把差异像素涂成品红的标注图。`-ChannelTolerance` 默认 8(跨机器抗锯齿抖动),
做交互检测时建议压到 2, 见下。

### `interaction_smoke.ps1` — 证明"点了确实有效果"

```powershell
powershell -File tools/interaction_smoke.ps1 -OutDir .\smoke
```

每个用例抓两张图(**同一页面的无交互版** 与 **带 `--hover`/`--click` 版**), 然后要求差异像素占比在阈值
以上。差异太小 = 交互没生效(控件改名了、命中矩形错位、事件没注入进去)。当前 9 个用例:

| 用例 | 断言 | 实测(容差 2) |
| --- | --- | --- |
| `stable_repeat` | 同参数跑两遍必须逐像素一致 | `0.0000%` |
| `hover_button` | 悬停高亮可见 | `0.267%` |
| `click_checkbox` | 点击真的翻转了状态 | `0.049%` |
| `click_nav` | 点导航项换了页面 | `0.825%` |
| `click_toast` | 气泡出现在右下角 | `2.32%` |
| `click_dialog` | 模态对话框盖住整屏 | `94.6%` |
| `click_theme` | 主题开关换了全局配色 | `99.98%` |
| `click_msgbar` | 贴边消息条出现在顶部中央 | `1.36%` |
| `missing_probe` | 不存在的 KEY 必须以退出码 3 报错 | `rc=3` |

`stable_repeat` 和 `missing_probe` 是**元用例**: 前者证明截图链路可复现(否则上面所有基线都不可信),
后者证明 KEY 查找不是摆设(否则"点了个空"也会被判成通过)。

阈值为什么这么定: 容差 8 会把 WinUI 真实的悬停高亮(只有几个色阶的差)当成噪声吃掉 —— 实测
`hover_button` 在容差 1 下差 2316 个像素, 容差 8 下只剩 8 个。所以默认容差取 2: 逐像素复现用例在
容差 2 下仍然是 0 个像素, 而悬停能露出来。

### 抓图方式

只用 `PrintWindow(hwnd, hdc, PW_RENDERFULLCONTENT)`: 不把窗口提到前台、不抢焦点、不动真实光标,
别的窗口压在上面也不会串进来。抓之前 `SetProcessDPIAware()`, 位图先用洋红铺满 —— `PrintWindow`
万一没画全, 结果一眼就能看出来而不是悄悄留黑块。

**不要用** `SetCursorPos` + `mouse_event`(全局输入, 会误点到用户自己的窗口), 也**不要用**
`PostMessage(WM_MOUSEMOVE/WM_LBUTTONDOWN)`(`imgui_impl_win32.cpp` 会把它当重复输入丢掉)。

## 6. 单元测试

跟演示程序无关的另一套东西: `tests/fluent_tests.cpp` 只建 ImGui 上下文, 不接渲染后端,
靠 `NewFrame()/Render()` 驱动全部控件, 653 项断言, 无需窗口与 GPU。

```powershell
cmake -S . -B build/win -G "MinGW Makefiles" -DFLUENT_BUILD_TESTS=ON
cmake --build build/win -j 8
ctest --test-dir build/win --output-on-failure
```

让 CMake 自己选生成器(装了 VS 就是 Visual Studio)时是多配置的, 两条命令都要带配置:
`cmake --build build/win --config Release` / `ctest --test-dir build/win -C Release`。
漏了 `-C` 时 ctest 报 `Test not available without configuration`, 并把用例记成 `***Not Run`。

覆盖: 主题令牌的实测取值 / `Settings` 的 JSON 语义与落盘 / 动画状态表的收敛与回收 / 全部控件无渲染
后端跑若干帧不出断言 / Toast 与 MessageBar 的队列计时、限流与八方向定位 /
**Toast / MessageBar 在 draw data 里必须排在宿主窗口之后** / Dialog 开关时机。

headless 的一个必要接线: 没有渲染后端时 ImGui 不会替你建字体图集, `NewFrame()` 会 assert,
所以建上下文后要 `io.Fonts->Build()`。
