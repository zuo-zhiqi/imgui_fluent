# fluent — WinUI 3 / Fluent Design 风格的 Dear ImGui 控件库

针对 **Dear ImGui 1.93(docking 分支)** 实现的一层控件库: 把 WinUI 3 的色彩令牌、度量、
圆角、悬停/按压动画和弹层行为搬到 ImGui 上, 同时保留 ImGui 的使用惯例(交互触发时返回 `true`)。

原生 ImGui 控件(菜单、表格、选项卡、树、滚动条、弹窗…)也会被 `Fluent::ApplyTheme()` 一并
改成 Fluent 观感, 所以混用不会出现"两套皮肤"。

![演示程序: 主页(深色)](docs/assets/demo-home.png)

## 特性

- **57 组控件, 一个控件一个文件**: 基础 38 组(Button/IconButton、ToggleSwitch、Checkbox、
  RadioButton、InputText、NumberBox、Combo、MultiSelectComboBox、SuggestBox、KeyBinder、
  CalendarPicker、Roller、Slider、Drag、ColorEdit、ListBox、Tree、Table、Tabs、Menu、Breadcrumb、
  Card、ToolBar、StatusBar、FlowLayout、NavPane、Badge、Progress、Plot、LCDNumber、
  Separator、Tooltip、Toast、MessageBar、ContentDialog、TitleBar…)之外新增:
  InfoBar、DropDownButton/SplitButton/ToggleSplitButton、Image/ImageButton、PersonPicture、
  AnimatedIcon、SelectorBar、Expander、ListView(多选/键盘/虚拟化)、RatingControl、RangeSlider、
  TimePicker、PipsPager、RepeatButton、Chip/ChipInput、SettingsCard、Skeleton、Splitter、
  TeachingTip、CommandBar。
- **主题令牌照 WinUI 3 取值**: 深浅两套 `Palette`(27 个颜色令牌)+ 14 项度量, 圆角与间距跟着
  字号等比缩放(`FontSizeBase` 是唯一缩放旋钮)。
- **动画状态有界**: 悬停/按压/选中使用库内定长表(512 通道上限、空闲 2 秒回收、LRU 挤出),
  不往 `ImGuiStorage` 里无限堆状态。
- **滚轮平滑滚动**: `Fluent::SmoothScrollY()` 把原生的一格瞬移改成约 150ms 的指数逼近,
  拖动滚动条、键盘翻页和程序化滚动仍按原生方式生效。
- **弹层**: Toast 队列(自动断行、悬停暂停、限流)、八方向贴边的 MessageBar 与
  ContentDialog(模态遮罩、默认按钮吃回车), 都画在主窗口之上。
- **自绘标题栏**: 纯 ImGui 绘制; Windows 用 Win32 非客户区接线, 保留系统缩放边框、贴边吸附和
  Win11 圆角, Linux/macOS 的演示程序用 `SDL_SetWindowHitTest` 接回拖动/缩放命中。
- **跨平台字体**: `LoadFonts()` 按平台探测系统字体(Windows Segoe/微软雅黑, Linux Noto/文泉驿,
  macOS 系统字体, Noto CJK 合集显式选简体中文 SC face, 避免日文字形把“复”等字压窄),
  图标字体在 Linux 上也会探测 `WindowsFonts` / 用户字体目录 / Wine 前缀等常见位置,
  也可用 `FontConfig` 或环境变量指定; 仍找不到图标字体时控件里的图标会退化成矢量简图, 不会显示缺字 '?'。
  `SyncStyleFromPalette()` 让自定义配色同步到原生控件。
- **JSON 设置持久化**: 扁平标量 JSON, 解析全有或全无, 保存自动建目录。
- **完整演示程序**: 9 个导航页；其中“全部控件”页把文字/按钮/选择/输入/数值/颜色/组合框/
  列表/树/表格/选项卡/图表/布局/菜单/弹层/反馈/对话框等全部控件各摆至少一次, 覆盖主要变体和状态；
  新增“新增控件”页集中展示 InfoBar、SplitButton、ListView、RatingControl、RangeSlider、TimePicker、
  Chips、SettingsCard、CommandBar、TeachingTip、Splitter 等新组件与交互。
- **反馈与输入增强**: InfoBar 常驻信息条；Toast/MessageBar 支持操作按钮与去重键；InputTextEx
  支持校验状态、提示文字、字数计数、清除与密码显隐；ChipInput 支持逗号/回车分词与 Backspace 删除。
- **ListView 多选与虚拟化**: 基于 ImGui 1.93 多选 API 的 `BeginListView/ListViewItem`，支持
  Ctrl/Shift 区间选择、Ctrl+A、键盘导航与 `ListViewVirtual`(ImGuiListClipper)。“Tabs”页支持
  未保存圆点、新建按钮、右侧 trailing 按钮、标签内重命名，重排/溢出下拉使用原生 flags。
- **扩展的现有控件**: Progress 新增不确定进度条与确定值圆环；MenuFlyout 新增图标/复选/单选项与分组；
  TreeView 新增复选框/三态/拖拽重排/操作按钮；TableView 新增整行选中、空/加载占位与分页；
  NavigationView 新增 Top 模式、层级缩进、徽标与搜索框。
- **库本身只依赖 Dear ImGui**, 没有第二份第三方库(非 Windows 演示程序额外需要 SDL2 + OpenGL)。

## 三十秒上手

```cpp
#include "im_fluent.h"

Fluent::ApplyTheme(true);                  // 深色主题, 在 ImGui::StyleColorsDark() 之后
Fluent::LoadFonts(16.0f, true);            // Segoe UI + 微软雅黑 + 图标字体

if (Fluent::Button("保存", Fluent::ButtonVariant::Accent))
    Fluent::ShowToast("已保存", "配置写入完成。", Fluent::ToastVariant::Success);

Fluent::Toasts().Render();                 // 每帧末尾调一次(MessageBars().Render() 同理)
```

## 接入

把本仓库放进你的工程(例如 `third_party/fluent`), 然后:

```cmake
add_subdirectory(third_party/fluent)
target_link_libraries(my_app PRIVATE fluent::fluent)
```

imgui 依赖按四档解析: 已有 `imgui`/`imgui::imgui` 目标 → `FLUENT_IMGUI_ROOT` 下的源码 →
FetchContent 拉取 `v1.93.0-docking` → 报错。只需要 `#include "im_fluent.h"`。
细节见[上手指南](docs/zh-CN/getting-started.md)。

## 构建与自检

构建目录统一放在 `build/` 下: `build/win`(Windows)、`build/linux`(Linux Release)、
`build/linux-debug`(Linux Debug)。CMake 缓存不能跨平台/生成器复用, 换平台或生成器时删掉对应子目录重配。

Windows(MinGW / MSVC):

```powershell
# 在仓库根目录执行
cmake -S . -B build/win -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release -DFLUENT_BUILD_TESTS=ON -DFLUENT_BUILD_DEMO=ON
cmake --build build/win -j 8
ctest --test-dir build/win --output-on-failure      # 653 项断言, 无需窗口/GPU
build/win/im_fluent_demo/im_fluent_demo.exe         # Win32 + DX11 演示程序

# 视觉回归(真截图、真像素, 不抢焦点不动光标)
powershell -File tools/capture_visuals.ps1 -OutDir .\visual_captures
powershell -File tools/interaction_smoke.ps1 -OutDir .\visual_smoke
```

Linux(演示程序走 SDL2 + OpenGL 3; 只建库和 headless 测试则不需要 SDL):

```bash
# Ubuntu/Debian 先装演示程序依赖: sudo apt install libsdl2-dev libgl1-mesa-dev
cmake -S . -B build/linux -G Ninja -DCMAKE_BUILD_TYPE=Release \
      -DFLUENT_BUILD_TESTS=ON -DFLUENT_BUILD_DEMO=ON
cmake --build build/linux -j 8
ctest --test-dir build/linux --output-on-failure      # 653 项断言, 无需窗口/GPU
build/linux/im_fluent_demo/im_fluent_demo             # 需要 X11/Wayland 显示与 OpenGL 3
```

CMake 按平台自动选择演示程序后端: Windows 是 Win32 + DirectX 11, 其他平台是 SDL2 + OpenGL 3。
`tools/*.ps1` 的截图/像素/交互脚本仍然只支持 Windows, 但 Linux 下可选参数与探针行为一致。
Linux 主机上装了 MinGW 时也可以交叉编译 Windows 版:

```bash
cmake -S . -B build/win -G Ninja -DCMAKE_TOOLCHAIN_FILE=cmake/mingw-w64-toolchain.cmake \
      -DCMAKE_BUILD_TYPE=Release -DFLUENT_BUILD_TESTS=ON -DFLUENT_BUILD_DEMO=ON
cmake --build build/win -j 8      # 产出 build/win/im_fluent_demo/im_fluent_demo.exe
```

换 MSVC 就把生成器留给 CMake 自己选(Visual Studio), 但要注意它是多配置的:
`cmake --build build/win --config Release`, `ctest --test-dir build/win -C Release`。
详见[上手指南](docs/zh-CN/getting-started.md)的方式 B。

## 目录

| 路径 | 内容 |
| --- | --- |
| `im_fluent.h` | 唯一需要包含的总入口: 公共类型 + 汇总 `widgets/*.h` |
| `im_fluent_core.cpp` | 全局状态、`ApplyTheme()`、`LoadFonts()`、动画状态表 |
| `im_fluent_internal.h` | 库内部辅助(不面向使用者) |
| `fluent_icons.h` | Segoe 图标字形码点常量 |
| `settings.h` / `settings.cpp` | JSON 设置持久化 |
| `widgets/<控件>.h/.cpp` | 一个控件一个文件, 共 57 组(另有 `smooth_scroll`) |
| `platform/win32_title_bar.h/.cpp` | 自绘标题栏的 Win32 接线(会拉进 `windows.h`) |
| `examples/im_fluent_demo/` | 演示程序: Windows 用 Win32 + DirectX 11, 其他平台用 SDL2 + OpenGL 3(可被脚本驱动) |
| `tests/fluent_tests.cpp` | 无渲染后端的 headless 单元测试, 挂进 `ctest` |
| `tools/*.ps1` | 截图 / 像素比对 / 交互冒烟三个 PowerShell 脚本 |
| `cmake/mingw-w64-toolchain.cmake` | Linux 上用 MinGW 交叉编译 Windows 演示程序的可选工具链 |
| `docs/zh-CN/` | 中文文档: 上手、API 总览、演示程序说明 |

## 文档

- [上手指南](docs/zh-CN/getting-started.md) — 构建、接线、DPI、常见坑
- [API 总览](docs/zh-CN/api-overview.md) — 全部控件与签名, 按类别整理
- [演示程序与视觉回归](docs/zh-CN/demo.md) — 命令行状态驱动、三个 PowerShell 工具
- [CHANGELOG.md](CHANGELOG.md) · [LICENSE](LICENSE) · [NOTICE.md](NOTICE.md)
