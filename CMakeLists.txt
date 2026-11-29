cmake_minimum_required(VERSION 3.10.0)
project(MANDELBROT_CPP VERSION 0.1.0 LANGUAGES C CXX)

find_package(SDL3 QUIET)
if(!SDL3_FOUND)
    add_subdirectory(thirdparty/sdl EXCLUDE_FROM_ALL)
endif()

add_executable(MANDELBROT_CPP 
src/main.cpp 
src/program.cpp 
thirdparty/imgui/imgui.cpp
thirdparty/imgui/imgui_demo.cpp
thirdparty/imgui/imgui_draw.cpp
thirdparty/imgui/imgui_tables.cpp
thirdparty/imgui/imgui_widgets.cpp
thirdparty/imgui/backends/imgui_impl_sdl3.cpp
thirdparty/imgui/backends/imgui_impl_sdlgpu3.cpp
)
target_include_directories(MANDELBROT_CPP PRIVATE 
    include 
    thirdparty/imgui
)

target_link_libraries(MANDELBROT_CPP PRIVATE SDL3::SDL3)

install(TARGETS MANDELBROT_CPP)

