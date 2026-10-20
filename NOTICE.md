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
- 版本: 1.93 系列, `docking` 分支(`IMGUI_VERSION_NUM = 19297` 起)。
- 用法: `fluent::fluent` 以静态库形式链接 imgui, 头文件与源码均未做任何修改。
- ImGui 自带的 `imstb_rectpack.h` / `imstb_textedit.h` / `imstb_truetype.h` 由 Sean Barrett 等人
  以 Public Domain / MIT 提供, 许可信息在各文件头部。

## Windows 系统字体

`Fluent::LoadFonts()` 在运行时按绝对路径从 `C:/Windows/Fonts/` 探测并加载:

| 用途 | 字体 | 实际探测的文件 |
| --- | --- | --- |
| 基础字体 | Segoe UI Variable → Segoe UI → Arial | `segoevls.ttf` / `segoeui.ttf` / `arial.ttf` |
| 半粗体(标题层级) | Segoe UI Bold | `segoeuib.ttf` |
| 中文 | Microsoft YaHei(微软雅黑) | `msyh.ttc` |
| 图标 | Segoe Fluent Icons → Segoe MDL2 Assets | `SegoeIcons.ttf` / `segmdl2.ttf` |

这些字体归 Microsoft 所有, 授权随 Windows 版本与设备的许可条款走, **不随本库分发**。
在非 Windows 平台或缺字体的机器上, 加载会失败并返回 `false`(不 assert), 界面退化为默认字体、
图标位置留空; 需要保证观感时请自行 `io.Fonts->AddFontFromFileTTF()` 换成有授权的字体,
再调 `Fluent::ApplyTheme()` 之后的度量设置。

## WinUI 3 / Fluent Design

本库的控件外观参照 Microsoft 公开的 Fluent Design 与 WinUI 3 设计规范(令牌命名如
`AccentFillColorDefault`、`CardBackgroundFillColorDefault`, 度量如 32px 控件高度、4px 控件圆角)。
这是一份**独立实现**: 不包含、不反编译任何 Microsoft 设计源文件、XAML 资源或二进制资产,
与 Microsoft 无隶属或背书关系。"WinUI"、"Fluent"、"Segoe"、"Microsoft YaHei" 是 Microsoft 的商标。

## 本仓库自己写的部分

本仓库根目录(含 `widgets/`、`platform/`、`tests/`、`tools/`、`docs/`)与 `examples/im_fluent_demo/`
属于本库作者, 按上面的 MIT 条款发布。`tools/*.ps1` 是纯 PowerShell + `System.Drawing` 实现,
不引入额外的第三方模块。README 里的截图由演示程序自己渲染、`tools/capture_visuals.ps1` 抓取。
