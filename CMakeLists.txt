cmake_minimum_required(VERSION 3.15)
project(ColorTriggerbot CXX C)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include_directories(
    src
    third_party/imgui
)

set(IMGUI_SOURCES
    third_party/imgui/imgui.cpp
    third_party/imgui/imgui_draw.cpp
    third_party/imgui/imgui_widgets.cpp
    third_party/imgui/imgui_tables.cpp
    third_party/imgui/imgui_impl_win32.cpp
    third_party/imgui/imgui_impl_dx11.cpp
)

set(APP_SOURCES
    src/main.cpp
    src/config.cpp
    src/dxgi_capture.cpp
    src/color_detector.cpp
    src/input_fire.cpp
    src/gui_overlay.cpp
    ${IMGUI_SOURCES}
)

add_executable(ColorTriggerbot WIN32 ${APP_SOURCES})

target_link_libraries(ColorTriggerbot PRIVATE
    d3d11
    dxgi
    d3dcompiler
    dwmapi
    gdi32
    user32
)

# Compiler optimization flags for maximum performance
if(MSVC)
    target_compile_options(ColorTriggerbot PRIVATE /O2 /arch:AVX2 /W3)
else()
    target_compile_options(ColorTriggerbot PRIVATE -O3 -mavx2 -m64 -Wall)
    target_link_options(ColorTriggerbot PRIVATE -static -static-libgcc -static-libstdc++)
endif()
