# fluent - WinUI 3 / Fluent Design 风格的 Dear ImGui 控件库
#
# imgui 依赖按四档解析:
#   1) 调用方已经建好了 imgui / imgui::imgui 目标      -> 直接复用
#   2) FLUENT_IMGUI_ROOT(默认 = 本目录的上一级)下有 imgui.cpp -> 用那份源码建 imgui 目标
#   3) 都没有且 FLUENT_IMGUI_FETCH=ON                  -> FetchContent 拉取 ocornut/imgui
#   4) 仍然没有                                        -> 报错
#
# 独立使用(本仓库根目录就是库根):
#   cmake -S . -B build/linux -DFLUENT_BUILD_TESTS=ON -DFLUENT_BUILD_DEMO=ON   (Windows 用 build/win)
#
# 嵌进已有工程:
#   add_subdirectory(path/to/fluent)
#   target_link_libraries(my_app PRIVATE fluent::fluent)
cmake_minimum_required(VERSION 3.16)

if (CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_SOURCE_DIR)
    project(fluent VERSION 0.3.0 LANGUAGES CXX)
endif()

get_filename_component(FLUENT_IMGUI_DEFAULT_ROOT "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)
set(FLUENT_IMGUI_ROOT "${FLUENT_IMGUI_DEFAULT_ROOT}" CACHE PATH "Dear ImGui 源码根目录")
option(FLUENT_BUILD_DEMO "构建 examples/im_fluent_demo(Windows: Win32 + DirectX 11; 其他平台: SDL2 + OpenGL 3)" OFF)
option(FLUENT_BUILD_TESTS "构建 fluent_tests(无渲染后端的 headless 单元测试)" OFF)
option(FLUENT_IMGUI_FETCH "本地找不到 Dear ImGui 源码时用 FetchContent 拉取" ON)
set(FLUENT_IMGUI_FETCH_URL "https://github.com/ocornut/imgui.git" CACHE STRING
    "FetchContent 的 Dear ImGui 仓库地址(网络受限时可换镜像)")
set(FLUENT_IMGUI_FETCH_TAG "v1.93.0-docking" CACHE STRING
    "FetchContent 使用的 Dear ImGui tag(GIT_SHALLOW 要求是分支或 tag, 不能是裸 commit)")
option(FLUENT_IMGUI_FETCH_SHALLOW "FetchContent 浅克隆; 钉任意 commit 时需要关掉" ON)

# --------------------------------------------------------------- imgui ----
# FLUENT_IMGUI_SOURCE_DIR 只在"能拿到 imgui 源码树"时才有值:
# demo 需要其中的 backends/imgui_impl_win32.cpp 和 imgui_impl_dx11.cpp。
set(FLUENT_IMGUI_SOURCE_DIR "")

function(_fluent_make_imgui_target imgui_root)
    add_library(imgui STATIC
        "${imgui_root}/imgui.cpp"
        "${imgui_root}/imgui_draw.cpp"
        "${imgui_root}/imgui_tables.cpp"
        "${imgui_root}/imgui_widgets.cpp"
        "${imgui_root}/misc/cpp/imgui_stdlib.cpp")
    target_include_directories(imgui PUBLIC "${imgui_root}" "${imgui_root}/misc/cpp")
    if (MSVC)
        target_compile_options(imgui PRIVATE /utf-8)
    endif()
    add_library(imgui::imgui ALIAS imgui)
endfunction()

if (TARGET imgui::imgui)
    set(FLUENT_IMGUI_TARGET imgui::imgui)
    if (EXISTS "${FLUENT_IMGUI_ROOT}/imgui.cpp")
        set(FLUENT_IMGUI_SOURCE_DIR "${FLUENT_IMGUI_ROOT}")
    endif()
elseif (TARGET imgui)
    set(FLUENT_IMGUI_TARGET imgui)
    if (EXISTS "${FLUENT_IMGUI_ROOT}/imgui.cpp")
        set(FLUENT_IMGUI_SOURCE_DIR "${FLUENT_IMGUI_ROOT}")
    endif()
elseif (EXISTS "${FLUENT_IMGUI_ROOT}/imgui.cpp")
    _fluent_make_imgui_target("${FLUENT_IMGUI_ROOT}")
    set(FLUENT_IMGUI_TARGET imgui)
    set(FLUENT_IMGUI_SOURCE_DIR "${FLUENT_IMGUI_ROOT}")
elseif (FLUENT_IMGUI_FETCH)
    include(FetchContent)
    if (POLICY CMP0169)
        cmake_policy(SET CMP0169 OLD) # FetchContent_Populate: imgui 上游没有 CMakeLists.txt
    endif()
    FetchContent_Declare(imgui
        GIT_REPOSITORY "${FLUENT_IMGUI_FETCH_URL}"
        GIT_TAG "${FLUENT_IMGUI_FETCH_TAG}"
        GIT_SHALLOW ${FLUENT_IMGUI_FETCH_SHALLOW})
    FetchContent_GetProperties(imgui)
    if (NOT imgui_POPULATED)
        FetchContent_Populate(imgui)
    endif()
    _fluent_make_imgui_target("${imgui_SOURCE_DIR}")
    set(FLUENT_IMGUI_TARGET imgui)
    set(FLUENT_IMGUI_SOURCE_DIR "${imgui_SOURCE_DIR}")
else()
    message(FATAL_ERROR
        "找不到 imgui 目标, FLUENT_IMGUI_ROOT='${FLUENT_IMGUI_ROOT}' 下也没有 imgui.cpp, "
        "且 FLUENT_IMGUI_FETCH=OFF。请先创建 imgui::imgui 目标, 把 FLUENT_IMGUI_ROOT 指向一份 "
        "Dear ImGui 源码, 或打开 FLUENT_IMGUI_FETCH。")
endif()

# --------------------------------------------------------------- fluent ----
file(GLOB FLUENT_WIDGET_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_LIST_DIR}/widgets/*.cpp")
# platform/ 里是 Win32 标题栏接线(非 Win32 下整个文件被 #ifdef 掉, 编出来是空目标文件)
file(GLOB FLUENT_PLATFORM_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_LIST_DIR}/platform/*.cpp")

add_library(fluent STATIC
    "${CMAKE_CURRENT_LIST_DIR}/im_fluent_core.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/settings.cpp"
    ${FLUENT_WIDGET_SOURCES}
    ${FLUENT_PLATFORM_SOURCES})
add_library(fluent::fluent ALIAS fluent)

target_compile_features(fluent PUBLIC cxx_std_17)
# 控件头文件按 "im_fluent_internal.h" 直接引用, widgets/*.cpp 也用它, 所以库根要在搜索路径里
target_include_directories(fluent PUBLIC "${CMAKE_CURRENT_LIST_DIR}")
if (FLUENT_IMGUI_SOURCE_DIR)
    target_include_directories(fluent PUBLIC "${FLUENT_IMGUI_SOURCE_DIR}")
endif()
target_link_libraries(fluent PUBLIC ${FLUENT_IMGUI_TARGET})
if (WIN32)
    # platform/win32_title_bar.cpp 用 DwmSetWindowAttribute 请求 Win11 圆角
    target_link_libraries(fluent PRIVATE dwmapi)
endif()

# 库里有大量中文字面量, MSVC 不显式声明源码编码会按本地代码页解读
if (MSVC)
    target_compile_options(fluent PRIVATE /utf-8)
    # getenv/fopen/strcat 是标准 C, MSVC 却给它们发 C4996; 跨平台代码不用 *_s 扩展
    target_compile_definitions(fluent PRIVATE _CRT_SECURE_NO_WARNINGS)
endif()

# ---------------------------------------------------------------- demo ----
if (FLUENT_BUILD_DEMO)
    if (FLUENT_IMGUI_SOURCE_DIR AND EXISTS "${CMAKE_CURRENT_LIST_DIR}/examples/im_fluent_demo/main.cpp")
        add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/examples/im_fluent_demo"
                         "${CMAKE_CURRENT_BINARY_DIR}/im_fluent_demo")
    else()
        message(WARNING "FLUENT_BUILD_DEMO=ON, 但拿不到 Dear ImGui 源码树(需要其中的 backends/), demo 不构建")
    endif()
endif()

# --------------------------------------------------------------- tests ----
# 无窗口的 headless 测试: 只建 ImGui 上下文, 不接渲染后端, 靠 ImGui::NewFrame/EndFrame
# 驱动控件。退出码 0 = 全部通过, 因此能直接挂进 ctest。
if (FLUENT_BUILD_TESTS)
    add_executable(fluent_tests "${CMAKE_CURRENT_LIST_DIR}/tests/fluent_tests.cpp")
    target_link_libraries(fluent_tests PRIVATE fluent::fluent)
    if (MSVC)
        target_compile_options(fluent_tests PRIVATE /utf-8)
        target_compile_definitions(fluent_tests PRIVATE _CRT_SECURE_NO_WARNINGS)
    endif()
    # Debug 下去掉 NDEBUG 才能留住 ImGui 的 IM_ASSERT; MinGW 下别加 -mwindows, 否则 stdout 看不见
    if (CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_SOURCE_DIR)
        enable_testing()
    endif()
    add_test(NAME fluent_tests COMMAND fluent_tests)
endif()
