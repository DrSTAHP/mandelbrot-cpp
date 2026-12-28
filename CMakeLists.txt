cmake_minimum_required(VERSION 3.10.0)
project(MANDELBROT_CPP VERSION 0.5.0 LANGUAGES C CXX)

option(MANDELBROT_VENDORED "Use vendored libraries" ON)

if(MANDELBROT_VENDORED)
    add_subdirectory(thirdparty/sdl EXCLUDE_FROM_ALL)
else()
    find_package(SDL3 REQUIRED CONFIG REQUIRED COMPONENTS SDL3-shared)
endif()

add_subdirectory(thirdparty/glm)

if(UNIX OR APPLE)
    find_program(GLSLANG_COMPILER glslang REQUIRED)
elseif(WIN32)
    find_program(GLSLANG_COMPILER glslang HINTS ${PROJECT_SOURCE_DIR}/thirdparty/glslang/bin REQUIRED)
endif()

add_custom_command(
    OUTPUT ${PROJECT_SOURCE_DIR}/include/shaders/vert.h
    COMMAND ${GLSLANG_COMPILER} -V src/shaders/vertex.vert --vn pVertShaderBytes -o include/shaders/vert.h 
    WORKING_DIRECTORY ${PROJECT_SOURCE_DIR}
    DEPENDS ${PROJECT_SOURCE_DIR}/src/shaders/vertex.vert
    COMMENT "Compiling vertex shader..." 
    VERBATIM
)

add_custom_command(
    OUTPUT ${PROJECT_SOURCE_DIR}/include/shaders/frag.h
    COMMAND ${GLSLANG_COMPILER} -V src/shaders/fragment.frag --vn pFragShaderBytes -o include/shaders/frag.h 
    WORKING_DIRECTORY ${PROJECT_SOURCE_DIR}
    DEPENDS ${PROJECT_SOURCE_DIR}/src/shaders/fragment.frag
    COMMENT "Compiling fragment shader..."
    VERBATIM
)

add_custom_command(
    OUTPUT ${PROJECT_SOURCE_DIR}/include/shaders/compute.h
    COMMAND ${GLSLANG_COMPILER} -V src/shaders/compute.comp --vn pComputeShaderBytes -o include/shaders/compute.h 
    WORKING_DIRECTORY ${PROJECT_SOURCE_DIR}
    DEPENDS ${PROJECT_SOURCE_DIR}/src/shaders/compute.comp
    COMMENT "Compiling compute shader..."
    VERBATIM
)

add_custom_target(compile_shaders DEPENDS
    "${PROJECT_SOURCE_DIR}/include/shaders/vert.h"
    "${PROJECT_SOURCE_DIR}/include/shaders/frag.h"
    "${PROJECT_SOURCE_DIR}/include/shaders/compute.h"
)

add_executable(MANDELBROT_CPP 
src/main.cpp 
src/program.cpp
src/menus.cpp 
thirdparty/imgui/imgui.cpp
thirdparty/imgui/imgui_demo.cpp
thirdparty/imgui/imgui_draw.cpp
thirdparty/imgui/imgui_tables.cpp
thirdparty/imgui/imgui_widgets.cpp
thirdparty/imgui/backends/imgui_impl_sdl3.cpp
thirdparty/imgui/backends/imgui_impl_sdlgpu3.cpp
)

add_dependencies(MANDELBROT_CPP compile_shaders)

if((UNIX OR APPLE) AND MANDELBROT_VENDORED)
set_target_properties(MANDELBROT_CPP PROPERTIES
  INSTALL_RPATH "$ORIGIN/bin"
  BUILD_WITH_INSTALL_RPATH TRUE
)
endif()

target_include_directories(MANDELBROT_CPP PRIVATE 
    include 
    thirdparty/imgui
)

target_link_libraries(MANDELBROT_CPP PRIVATE SDL3::SDL3-shared)
target_link_libraries(MANDELBROT_CPP PRIVATE glm::glm-header-only)

install(TARGETS MANDELBROT_CPP DESTINATION .)

if((UNIX OR APPLE) AND MANDELBROT_VENDORED)
    install(FILES
            $<TARGET_FILE:SDL3::SDL3-shared>
            $<TARGET_SONAME_FILE:SDL3::SDL3-shared>
            DESTINATION bin
    )
elseif(WIN32)
    if(MANDELBROT_VENDORED)
        install(FILES
            $<TARGET_RUNTIME_DLLS:MANDELBROT_CPP>
            DESTINATION .
        )
    endif()
    install(FILES
            "/usr/x86_64-w64-mingw32/bin/libstdc++-6.dll"
            "/usr/x86_64-w64-mingw32/bin/libgcc_s_seh-1.dll"
            "/usr/x86_64-w64-mingw32/bin/libwinpthread-1.dll"
            DESTINATION .
    )
endif()

