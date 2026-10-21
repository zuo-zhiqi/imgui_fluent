# im_fluent_demo - Win32 + DirectX 11 演示程序
#
# 由仓库根目录的 CMakeLists.txt 在 FLUENT_BUILD_DEMO=ON 时引入, 那里会设好
# FLUENT_IMGUI_SOURCE_DIR(本地源码树或 FetchContent 拉下来的 Dear ImGui)。
# 不支持单独 configure 本目录: 它还需要 fluent::fluent 目标。
cmake_minimum_required(VERSION 3.16)

if (NOT FLUENT_IMGUI_SOURCE_DIR)
    message(FATAL_ERROR
        "im_fluent_demo 需要 fluent/CMakeLists.txt 提供的 FLUENT_IMGUI_SOURCE_DIR。"
        "请在仓库根目录 configure, 并加 -DFLUENT_BUILD_DEMO=ON。")
endif()
set(_fluent_backends "${FLUENT_IMGUI_SOURCE_DIR}/backends")

add_executable(im_fluent_demo
    "${CMAKE_CURRENT_LIST_DIR}/main.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/demo_options.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/demo_probe.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/demo_ui.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/demo_cards.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/page_home.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/page_components.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/page_input.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/page_views.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/page_settings.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/page_notifications.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/page_extended.cpp"
    "${_fluent_backends}/imgui_impl_win32.cpp"
    "${_fluent_backends}/imgui_impl_dx11.cpp")

target_include_directories(im_fluent_demo PRIVATE "${_fluent_backends}")
target_link_libraries(im_fluent_demo PRIVATE fluent::fluent)

if (MSVC)
    target_compile_options(im_fluent_demo PRIVATE /utf-8)
endif()

if (WIN32)
    # main.cpp 里的 #pragma comment(lib, "d3d11.lib") 只对 MSVC 生效, MinGW 要显式给;
    # dwmapi / d3dcompiler 由 imgui_impl_win32 / imgui_impl_dx11 需要。
    target_link_libraries(im_fluent_demo PRIVATE d3d11 dwmapi d3dcompiler)
endif()
