# im_fluent_demo - Windows: Win32 + DirectX 11; 其他平台: SDL2 + OpenGL 3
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

# 界面代码与平台无关, 两个后端共用
set(_fluent_demo_common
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
    "${CMAKE_CURRENT_LIST_DIR}/page_all_controls.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/page_new_controls.cpp")

if (WIN32)
    add_executable(im_fluent_demo
        "${CMAKE_CURRENT_LIST_DIR}/main.cpp"
        ${_fluent_demo_common}
        "${_fluent_backends}/imgui_impl_win32.cpp"
        "${_fluent_backends}/imgui_impl_dx11.cpp")

    target_include_directories(im_fluent_demo PRIVATE "${_fluent_backends}")
    target_link_libraries(im_fluent_demo PRIVATE fluent::fluent)

    if (MSVC)
        target_compile_options(im_fluent_demo PRIVATE /utf-8)
    endif()

    # main.cpp 里的 #pragma comment(lib, "d3d11.lib") 只对 MSVC 生效, MinGW 要显式给;
    # dwmapi / d3dcompiler 由 imgui_impl_win32 / imgui_impl_dx11 需要。
    target_link_libraries(im_fluent_demo PRIVATE d3d11 dwmapi d3dcompiler winmm)
else()
    # SDL2: 优先用发行版自带的 CMake 包(SDL2::SDL2), 找不到再用 pkg-config
    find_package(SDL2 QUIET)
    if (NOT TARGET SDL2::SDL2)
        find_package(PkgConfig QUIET)
        if (PKG_CONFIG_FOUND)
            pkg_check_modules(SDL2 QUIET IMPORTED_TARGET sdl2)
        endif()
    endif()
    if (TARGET SDL2::SDL2)
        set(_fluent_sdl_target SDL2::SDL2)
    elseif (TARGET PkgConfig::SDL2)
        set(_fluent_sdl_target PkgConfig::SDL2)
    else()
        message(FATAL_ERROR
            "非 Windows 的演示程序需要 SDL2 开发包(CMake 目标 SDL2::SDL2 或 pkg-config sdl2)。"
            "Ubuntu/Debian: sudo apt install libsdl2-dev libgl1-mesa-dev; "
            "Fedora: sudo dnf install SDL2-devel mesa-libGL-devel。"
            "不想要演示程序可加 -DFLUENT_BUILD_DEMO=OFF。")
    endif()
    find_package(OpenGL REQUIRED)

    add_executable(im_fluent_demo
        "${CMAKE_CURRENT_LIST_DIR}/main_sdl.cpp"
        ${_fluent_demo_common}
        "${_fluent_backends}/imgui_impl_sdl2.cpp"
        "${_fluent_backends}/imgui_impl_opengl3.cpp")

    target_include_directories(im_fluent_demo PRIVATE "${_fluent_backends}")
    target_link_libraries(im_fluent_demo PRIVATE
        fluent::fluent ${_fluent_sdl_target} OpenGL::GL ${CMAKE_DL_LIBS})
endif()
