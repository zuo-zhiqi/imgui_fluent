@echo off
rem 在 "x64 Native Tools Command Prompt for VS 2022" 中运行, 产物: im_fluent_demo.exe
rem 前提: 本仓库位于一份 Dear ImGui 源码树内(即 ..\..\.. 下有 imgui.cpp)。
rem 公开用户请用 CMake: cmake -S . -B build -DFLUENT_BUILD_DEMO=ON (会自动 FetchContent 拉 imgui)。
setlocal
set FLUENT=..\..
set IMGUI=..\..\..

if not exist obj_msvc mkdir obj_msvc
cl /nologo /EHsc /utf-8 /MD /O2 /D_CRT_SECURE_NO_WARNINGS /Foobj_msvc\ ^
   /I%IMGUI% /I%FLUENT% /I%IMGUI%\backends ^
   main.cpp demo_options.cpp demo_probe.cpp demo_ui.cpp demo_cards.cpp ^
   page_home.cpp page_components.cpp page_input.cpp page_views.cpp ^
   page_settings.cpp page_notifications.cpp page_extended.cpp ^
   %FLUENT%\im_fluent_core.cpp %FLUENT%\settings.cpp ^
   %FLUENT%\widgets\*.cpp %FLUENT%\platform\*.cpp ^
   %IMGUI%\imgui.cpp %IMGUI%\imgui_draw.cpp %IMGUI%\imgui_tables.cpp ^
   %IMGUI%\imgui_widgets.cpp %IMGUI%\imgui_demo.cpp ^
   %IMGUI%\backends\imgui_impl_win32.cpp %IMGUI%\backends\imgui_impl_dx11.cpp ^
   /Fe:im_fluent_demo.exe /link d3d11.lib
if errorlevel 1 (
   echo 编译失败
   exit /b 1
)
echo 编译成功: im_fluent_demo.exe
