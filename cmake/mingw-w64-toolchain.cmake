# 在 Linux 上交叉编译 Windows 版(im_fluent_demo.exe / fluent_tests.exe):
#   cmake -S . -B build/win -G Ninja \
#         -DCMAKE_TOOLCHAIN_FILE=cmake/mingw-w64-toolchain.cmake \
#         -DCMAKE_BUILD_TYPE=Release -DFLUENT_BUILD_TESTS=ON -DFLUENT_BUILD_DEMO=ON
# 需要系统安装 x86_64-w64-mingw32-g++ / gcc / windres(Debian/Ubuntu: g++-mingw-w64-x86-64)。
# 产出的 .exe 需在 Windows(或 Wine)上运行; 在 Windows 本机构建时不要用这个工具链,
# 直接给 build/win 配置 MinGW Makefiles 或 Visual Studio 生成器即可。
set(CMAKE_SYSTEM_NAME Windows)
set(CMAKE_SYSTEM_PROCESSOR x86_64)
set(CMAKE_C_COMPILER x86_64-w64-mingw32-gcc)
set(CMAKE_CXX_COMPILER x86_64-w64-mingw32-g++)
set(CMAKE_RC_COMPILER x86_64-w64-mingw32-windres)
