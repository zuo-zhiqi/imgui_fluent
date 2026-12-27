# 第三方声明 / NOTICE

本仓库的代码以 MIT 许可发布, 见 [`LICENSE`](LICENSE)。

## Dear ImGui

- 许可: The MIT License (MIT), Copyright (c) 2014-2026 Omar Cornut。
  上游仓库: <https://github.com/ocornut/imgui>, 许可全文见其根目录 `LICENSE.txt`。
- **本仓库不包含也不重新分发 Dear ImGui 的源码。** 构建时有三种取得方式(见 `CMakeLists.txt`):
  1. 调用方已经建好了 `imgui` / `imgui::imgui` 目标 → 直接链接;
  2. `FLUENT_IMGUI_ROOT` 指向一份本地 Dear ImGui 源码树 → 用那份源码编译;
  3. 都没有时, 由 CMake FetchContent 在**配置阶段**从上游仓库拉取 `FLUENT_IMGUI_FETCH_TAG`
     (默认 `v1.93.0-docking`)。
- 版本: 1.93.0, `docking` 分支(`IMGUI_VERSION_NUM = 19300`)。
- 用法: `fluent::fluent` 以静态库形式链接 imgui, 头文件与源码均未做任何修改。
- ImGui 自带的 `imstb_rectpack.h` / `imstb_textedit.h` / `imstb_truetype.h` 由 Sean Barrett 等人
  以 Public Domain / MIT 提供, 许可信息在各文件头部。

## 系统字体

`Fluent::LoadFonts()` 默认在运行时按平台探测系统字体, 也可以传 `FontConfig` 或设置环境变量
`FLUENT_FONT` / `FLUENT_FONT_BOLD` / `FLUENT_FONT_CJK` / `FLUENT_FONT_ICONS` 显式指定路径:

| 用途 | Windows | Linux | macOS |
| --- | --- | --- | --- |
| 基础字体 | Segoe UI Variable → Segoe UI → Arial | DejaVu Sans / Noto Sans / Liberation Sans | SFNS / Helvetica / Arial |
| 半粗体 | Segoe UI Bold | DejaVu Sans Bold / Noto Sans Bold | Helvetica |
| 中文 | Microsoft YaHei(微软雅黑) | Noto Sans CJK / 文泉驿 / Droid Sans Fallback | PingFang / STHeiti |
| 图标 | Segoe Fluent Icons → Segoe MDL2 Assets | 无内置候选(需用 `FLUENT_FONT_ICONS` 指定) | 无内置候选 |

这些字体归各自厂商所有, 授权随操作系统与设备的许可条款走, **不随本库分发**。
缺字体时 `LoadFonts()` 返回 `false`(不 assert), 界面退化为 ImGui 内置字体; 图标字体缺失时
依赖字形的控件会退化为替代字符。需要保证观感时请用 `FontConfig`/环境变量换成有授权的字体。

## WinUI 3 / Fluent Design

本库的控件外观参照 Microsoft 公开的 Fluent Design 与 WinUI 3 设计规范(令牌命名如
`AccentFillColorDefault`、`CardBackgroundFillColorDefault`, 度量如 32px 控件高度、4px 控件圆角)。
这是一份**独立实现**: 不包含、不反编译任何 Microsoft 设计源文件、XAML 资源或二进制资产,
与 Microsoft 无隶属或背书关系。"WinUI"、"Fluent"、"Segoe"、"Microsoft YaHei" 是 Microsoft 的商标。

## 本仓库自己写的部分

本仓库根目录(含 `widgets/`、`platform/`、`tests/`、`tools/`、`docs/`)与 `examples/im_fluent_demo/`
属于本库作者, 按上面的 MIT 条款发布。`tools/*.ps1` 是纯 PowerShell + `System.Drawing` 实现,
不引入额外的第三方模块。README 里的截图由演示程序自己渲染、`tools/capture_visuals.ps1` 抓取。
