# 上手指南

## 1. 前置条件

- **Dear ImGui 1.93(docking 分支)**。CMake 会依次尝试: 已有的 `imgui` 目标 → `FLUENT_IMGUI_ROOT`
  下的源码 → 自动 FetchContent 拉取 `v1.93.0-docking`(`IMGUI_VERSION_NUM = 19300`)。
  用到 `ImGuiStyle::FontSizeBase`、`ImTextureRef` 之前的 `ImGui::PushFont(ImFont*, float)` 重载、
  `ImGuiButtonFlags_EnableNav`、`ImGuiChildFlags_AlwaysUseWindowPadding`, 1.92 及更早版本编不过。
- C++17, CMake ≥ 3.16。
- `LoadFonts()` 按平台自动探测系统字体(Windows: Segoe UI / 微软雅黑 / Segoe Fluent Icons;
  Linux: DejaVu / Noto + Noto CJK / 文泉驿; macOS: 系统字体), 也可以用 `FontConfig` 或环境变量
  `FLUENT_FONT` / `FLUENT_FONT_BOLD` / `FLUENT_FONT_CJK` / `FLUENT_FONT_ICONS` 指定路径。
  字体缺失时返回 `false` 而不是 assert, 控件仍然可用。图标字体: Windows 自动找
  `SegoeIcons.ttf` / `segmdl2.ttf`; Linux 会探测 `WindowsFonts`、`~/.local/share/fonts`、`~/.fonts`、
  Wine 前缀等常见位置; 也可用 `FLUENT_FONT_ICONS` 显式指定。仍找不到时控件图标退化为矢量简图。
- 自绘标题栏(`Fluent::TitleBar`)的绘制跨平台; 窗口拖动/缩放/命中接线在 Windows 用
  `platform/win32_title_bar.h`, 非 Windows 的演示程序在 `main_sdl.cpp` 里用
  `SDL_SetWindowHitTest` 接好(矩形来自 `TitleBarGetHits`)。

## 2. 接进工程

### 方式 A: 作为子目录(推荐)

把本仓库放到你的工程里(例如 `third_party/fluent`), 在顶层 `CMakeLists.txt` 里:

```cmake
add_subdirectory(third_party/fluent)
target_link_libraries(my_app PRIVATE fluent::fluent)
```

`fluent::fluent` 会把库根和 ImGui 源码目录一起挂到 `target_include_directories(... PUBLIC)`,
所以只需要 `#include "im_fluent.h"`。

imgui 依赖按四档解析(见 `CMakeLists.txt` 头部注释):

1. 你已经建好了 `imgui::imgui` 或 `imgui` 目标 → 直接复用;
2. 否则用 `FLUENT_IMGUI_ROOT`(默认 = 本仓库的上一级)下的源码自建;
3. 否则 `FLUENT_IMGUI_FETCH=ON`(默认)时用 FetchContent 拉取 `FLUENT_IMGUI_FETCH_TAG`
   (默认 `v1.93.0-docking`);
4. 全都拿不到 → `FATAL_ERROR` 并提示怎么指路。

网络受限时可以用 `FLUENT_IMGUI_FETCH_URL` 换镜像; 想钉到某个 commit 就把 tag 换成 commit
并关掉浅克隆(浅克隆只接受分支/tag):

```cmake
set(FLUENT_IMGUI_FETCH_URL "https://your-mirror/imgui.git" CACHE STRING "" FORCE)
set(FLUENT_IMGUI_FETCH_TAG "<commit>" CACHE STRING "" FORCE)
set(FLUENT_IMGUI_FETCH_SHALLOW OFF CACHE BOOL "" FORCE)
add_subdirectory(third_party/fluent)
```

MSVC 下库内会加 `/utf-8`(源码里有大量中文字面量), 你自己的 target 也要加, 否则演示程序的中文会乱码。

### 方式 B: 直接配本仓库

构建目录统一放在 `build/` 下: `build/win`(Windows)、`build/linux`(Linux Release)、
`build/linux-debug`(Linux Debug)。CMake 缓存不能跨平台/生成器复用, 换平台或生成器时删掉对应子目录重配。

```powershell
# 在仓库根目录执行
# MinGW: 机器上装了 VS 时, 不给 -G 会默认选 Visual Studio 生成器, 所以这里必须写全
cmake -S . -B build/win -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release `
      -DFLUENT_BUILD_DEMO=ON -DFLUENT_BUILD_TESTS=ON
cmake --build build/win -j 8
ctest --test-dir build/win --output-on-failure

# MSVC: 不指定 -G 时 CMake 选 Visual Studio 生成器, 它是多配置的 —— CMAKE_BUILD_TYPE 会被忽略,
# 配置改在 build 步用 --config 给; 不需要先进 "Developer Command Prompt", MSBuild 自己找工具集
cmake -S . -B build/win -DFLUENT_BUILD_DEMO=ON -DFLUENT_BUILD_TESTS=ON
cmake --build build/win --config Release -j 8
ctest --test-dir build/win -C Release --output-on-failure
```

多配置生成器的产物带一层配置目录: `build/win/Release/fluent_tests.exe`、
`build/win/im_fluent_demo/Release/im_fluent_demo.exe`。单配置的 MinGW 路线没有这一层:

```text
build/win/fluent_tests.exe
build/win/im_fluent_demo/im_fluent_demo.exe
```

两个开关默认都是 `OFF`, 只库本身不需要它们。父目录里没有 Dear ImGui 源码也没关系, 默认会
FetchContent 拉取(需要网络; 离线环境请用 `-DFLUENT_IMGUI_ROOT=...` 指一份本地源码)。

Linux 下直接配本仓库(演示程序走 SDL2 + OpenGL 3; 只建库/测试不需要 SDL):

```bash
sudo apt install libsdl2-dev libgl1-mesa-dev     # Debian/Ubuntu
cmake -S . -B build/linux -G Ninja -DCMAKE_BUILD_TYPE=Release \
      -DFLUENT_BUILD_DEMO=ON -DFLUENT_BUILD_TESTS=ON
cmake --build build/linux -j 8
ctest --test-dir build/linux --output-on-failure
build/linux/im_fluent_demo/im_fluent_demo
```

需要 Debug 版时换一个同平台目录: `-B build/linux-debug -DCMAKE_BUILD_TYPE=Debug`。
在 Linux 上交叉编译 Windows 版用 `cmake/mingw-w64-toolchain.cmake`(需要 `mingw-w64`):

```bash
cmake -S . -B build/win -G Ninja -DCMAKE_TOOLCHAIN_FILE=cmake/mingw-w64-toolchain.cmake \
      -DCMAKE_BUILD_TYPE=Release -DFLUENT_BUILD_DEMO=ON -DFLUENT_BUILD_TESTS=ON
cmake --build build/win -j 8
```

### 方式 C: 不用 CMake 的 MSVC 直编

`examples/im_fluent_demo/build_msvc.bat` 是一份能抄的命令行清单(把 `widgets/*.cpp`、`platform/*.cpp`
和 imgui 的四个 .cpp 全列进去)。它假设本仓库位于一份 Dear ImGui 源码树内; 公开用户请走 CMake。
注意 `.bat` 要保持 CRLF 行尾。

## 3. 每帧要做什么

```cpp
ImGui::StyleColorsDark();               // 先给 ImGui 一个基线
Fluent::ApplyTheme(dark);               // 再覆盖成 Fluent 令牌(会同时改写 ImGuiStyle)
Fluent::LoadFonts(16.0f, true);         // 定下 FontSizeBase, 之后所有度量按它换算

while (running) {
    ImGui_ImplXXX_NewFrame();
    ImGui::NewFrame();

    ImGui::Begin("窗口");
    /* 控件 */
    ImGui::End();

    Fluent::Toasts().Render();          // 弹层: 放在所有窗口之后, 保证压在最上层
    Fluent::MessageBars().Render();     // 贴边消息条同理; 自绘标题栏时传 TitleBarHeight()
    ImGui::Render();
}
```

几个容易漏的点:

- **`ApplyTheme()` 必须在 `StyleColorsDark/Light()` 之后**, 否则会被原生样式盖掉。
- **自定义配色**: 先 `ApplyTheme(dark)`, 再改 `g_palette` 的字段, 然后调 `Fluent::SyncStyleFromPalette()`
  把派生出的原生控件配色一起刷新(否则只有 Fluent 控件变色, 原生菜单/表格还是旧色)。
- **`Toasts().Render()` 每帧一次**, 它同时负责推进队列计时和淡入淡出; 不调用则通知永远不消失也不出现。
- **`MessageBars().Render()` 也要每帧一次**, 计时与淡入淡出同样在 Render 里推进。用了自绘标题栏的宿主
  要传 `Fluent::MessageBars().Render(Fluent::TitleBarHeight())`, 上方与居中位置的条目才会避开标题栏。
- **`Dialog` 要画在主窗口作用域里**, 与当前停在哪个导航页无关(见 `api-overview.md` 的弹层一节)。

## 4. 度量与 DPI

库里所有 WinUI 度量都是**逻辑像素**, 通过 `Detail::Sc(v) = v * (ImGui::GetFontSize() / g_font_base)`
换算成当前帧的实际像素。因此:

- `LoadFonts(base_size)` 记录的 `g_font_base` 是换算基准;
- 改 `style.FontSizeBase` 会等比放大所有控件高度、圆角、内边距 —— 这是整套库的缩放旋钮;
- `Sc()` 只在**一帧之内**有意义(`GetFontSize()` 依赖当前帧), 不要把它的结果存成全局常量。

Win32 + DX11 演示程序里的 DPI 接线:

```cpp
style.ScaleAllSizes(main_scale);   // 非字体度量
style.FontScaleDpi = main_scale;   // 1.93 的字体缩放走这里
io.ConfigDpiScaleFonts = true;
```

注意: 上述全局缩放**只作用于字体和 `ImGuiStyle` 的度量**。宿主自己传给
`ImGui::PushItemWidth()` / `ImVec2` / `BeginListBox` 等接口的像素尺寸不会自动放大,
高 DPI 下要用 `ImGui::GetFontSize() / ImGui::GetStyle().FontSizeBase` 之类的逻辑→像素换算
(演示程序里是 `DemoSc()`), 否则控件会比文字窄、内部滚动区没有空间。
另外 `ImGui::PushFont(font, size)` 的 `size` 传未缩放基准字号, 不能再乘一次 DPI。

## 5. 自绘标题栏

分两层: `widgets/title_bar.*` 只管画和"哪个按钮被点了", 不碰平台头文件;
`platform/win32_title_bar.*` 负责让标题栏真的能拖、能贴边吸附、能保留系统缩放边框。
非 Windows 平台绘制同一个 `Fluent::TitleBar`; 演示程序的 SDL2 后端在
`examples/im_fluent_demo/main_sdl.cpp` 用 `SDL_SetWindowHitTest` 把
`TitleBarGetHits()` 的矩形接回窗口拖动/缩放, 可当接线参考。

```cpp
#include "platform/win32_title_bar.h"

HWND hwnd = CreateWindowW(..., WS_OVERLAPPEDWINDOW, ...);   // 样式照常给全
Fluent::Win32TitleBarInstall(hwnd);                         // 建窗后一次: 把非客户区压成 0

LRESULT WINAPI WndProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    if (ImGui_ImplWin32_WndProcHandler(h, m, w, l)) return true;
    LRESULT handled;
    if (Fluent::Win32TitleBarWndProc(h, m, w, l, &handled)) return handled;
    // ... 自己的 WM_SIZE / WM_DESTROY
}

// 每帧(NewFrame 之后, 内容主窗口之前):
Fluent::TitleBarConfig cfg;             // title 是 UTF-8 窄字符串
cfg.title = "我的应用";
cfg.icon  = Fluent::Icon::Home;         // 0 = 不画左侧图标
Fluent::TitleBarEvents ev;
Fluent::TitleBar(cfg, &ev);
if (ev.minimize)        ::ShowWindow(hwnd, SW_MINIMIZE);
if (ev.toggle_maximize) ::ShowWindow(hwnd, Fluent::TitleBarIsMaximized() ? SW_RESTORE : SW_MAXIMIZE);
if (ev.close)           ::DestroyWindow(hwnd);
// 内容主窗口从 vp->Pos.y + Fluent::TitleBarHeight() 开始铺, 高度减去它
```

`Install` 刻意保留 `WS_THICKFRAME | WS_MINIMIZEBOX | WS_MAXIMIZEBOX`: 缩放、贴边吸附、任务栏预览、
Win11 的圆角与阴影全靠这几个样式。

## 6. 设置持久化

```cpp
Fluent::Settings s;
char path[512];
if (Fluent::Settings::DefaultPath(path, sizeof(path), "my_app") > 0) {   // snprintf 式返回协议
    s.Load(path);
    bool dark = s.GetBool("theme.dark", true);
    s.SetBool("theme.dark", !dark);
    s.Save(path);                       // 会自动逐级创建目录
}
```

只支持"一个对象、值都是标量"的扁平 JSON; 遇到嵌套对象/数组、重复键、非法数字(前导 `+`、`01`、
`1e` 等)或对象后的尾随内容，`Parse()` 整份失败(不猜语义)。键上限 63 字节, 字符串值上限 159 字节。

## 7. 动画状态的回收

悬停/按压/选中这类标量动画的中间值存在库内一张定长表里(`Detail::AnimationStore`), 不是
`ImGui::GetStateStorage()`:

- 硬上限 512 个通道, 满了按 LRU 挤掉最久没刷新的;
- 空闲超过 2 秒的通道每 0.5 秒扫一次回收;
- 换 ImGui 上下文时整表作废 —— 光比上下文指针不可靠(销毁后重建很可能拿回同一块内存),
  所以额外用"时间倒退"作为第二个信号。

调试接口: `Fluent::AnimationStateCount()` / `Fluent::ResetAnimationStates()`。

## 8. 踩过的坑

| 症状 | 原因 |
| --- | --- |
| 通知/气泡看不见, 但队列里有内容、顶点也生成了 | 卡片窗口带了 `ImGuiWindowFlags_NoBringToFrontOnFocus`。这个标记在 ImGui 里是建窗口时 `push_front` 到 `g.Windows`, 而 `g.Windows` 从后往前画 —— 等于压到主窗口底下。不抢焦点应该只用 `NoFocusOnAppearing`。 |
| 无渲染后端的 headless 程序在 `NewFrame()` 里 assert 字体图集 | 没有 `ImGuiBackendFlags_RendererHasTextures` 时必须自己 `io.Fonts->Build()`。 |
| 控件尺寸算出来是 0 或离谱 | 在帧外调用了 `Sc()`。 |
| MSVC 编出来界面上全是问号 | 源文件是 UTF-8 但没加 `/utf-8`。 |
| 高 DPI 下图标/文字比预期大一圈 | `ImGui::PushFont(font, size)` 的 `size` 是**未缩放基准字号**, 1.93 还会再乘 `style.FontScaleDpi`; 不要传 `ImGui::GetFontSize()` 或已经乘过 DPI 的 `Sc()` / `vp->DpiScale` 结果, 直接传逻辑字号即可。 |
| 高 DPI 下控件显得很窄、字塞不下、内部滚动区没空间 | `PushItemWidth()` / `ImVec2` / `BeginListBox()` 的尺寸是像素, 不随 `FontScaleDpi` 自动放大; 按 `当前字号 / 基础字号` 换算(演示程序用 `DemoSc()`)。`IconButton` / `ToolButton` 的图标大小由 `g_metrics.IconSize` 控制。 |
| 自定义弹层顶部多出折叠箭头、右下角有缩放三角 | `ImGui::BeginPopupEx` 不像 `BeginPopup` 那样自动带 `NoTitleBar` / `NoResize`; 直接调用时要自己传, 否则标题栏会吃掉一行高度, 高内容(如 6 周月份)会溢出出滚动条。 |
| 截图两次不一样 | 没加 `--no-ini`(窗口位置被 `imgui.ini` 记住) / 没加 `--frozen`(演示程序自己的进度条与图表相位在动)。 |

## 9. 下一步

- 想看全部控件与签名 → [API 总览](api-overview.md)
- 想跑视觉回归 / 加自己的用例 → [演示程序与视觉回归](demo.md)
