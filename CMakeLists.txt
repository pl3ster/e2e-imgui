cmake_minimum_required(VERSION 3.24)

project(aegis_imgui_template LANGUAGES CXX)

if(NOT WIN32)
    message(FATAL_ERROR "aegis_imgui_template targets Windows x64 only")
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")
include(Dependencies)

add_library(aegis_imgui STATIC
    src/theme.cpp
    src/layout.cpp
    src/config.cpp
    src/draw.cpp
    src/icons.cpp
    src/widgets.cpp
    src/menu.cpp
    src/fonts_data.cpp
)
target_include_directories(aegis_imgui PUBLIC include)
target_link_libraries(aegis_imgui PUBLIC imgui_backend nlohmann_json::nlohmann_json)
target_compile_definitions(aegis_imgui PUBLIC NOMINMAX WIN32_LEAN_AND_MEAN UNICODE _UNICODE)
if(MSVC)
    target_compile_options(aegis_imgui PRIVATE /utf-8 /W4)
endif()

add_executable(aegis_demo WIN32
    demo/main.cpp
    demo/app.cpp
    demo/snapshot.cpp
    demo/win32_window.cpp
    demo/d3d11_renderer.cpp
)
target_include_directories(aegis_demo PRIVATE demo)
target_link_libraries(aegis_demo PRIVATE aegis_imgui d3d11 d3dcompiler dxgi gdiplus ole32)
target_compile_definitions(aegis_demo PRIVATE WINVER=0x0A00 _WIN32_WINNT=0x0A00)
if(MSVC)
    target_compile_options(aegis_demo PRIVATE /utf-8 /W4)
endif()

enable_testing()
add_subdirectory(tests)
