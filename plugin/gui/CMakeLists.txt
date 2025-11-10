cmake_minimum_required(VERSION 3.16)

# Project settings
project(gui)

# Find required packages
find_package(PkgConfig REQUIRED)
pkg_check_modules(SDL3 REQUIRED IMPORTED_TARGET sdl3)
pkg_check_modules(OPENGL REQUIRED IMPORTED_TARGET gl)

# Set C++ standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Source files
set(GUI_SOURCES
    main.cpp
)

# Add GUI library as STATIC to ensure proper linking
add_library(gui_lib STATIC ${GUI_SOURCES})

# Add ImGui sources to the target
set(IMGUI_SOURCES
    ${CMAKE_BINARY_DIR}/src/imgui.cpp
    ${CMAKE_BINARY_DIR}/src/imgui_demo.cpp
    ${CMAKE_BINARY_DIR}/src/imgui_draw.cpp
    ${CMAKE_BINARY_DIR}/src/imgui_tables.cpp
    ${CMAKE_BINARY_DIR}/src/imgui_widgets.cpp
    ${CMAKE_BINARY_DIR}/src/imgui_impl_sdl3.cpp
    ${CMAKE_BINARY_DIR}/src/imgui_impl_opengl3.cpp
)

# Add all sources to the target
target_sources(gui_lib PRIVATE
    ${IMGUI_SOURCES}
)

# Include directories
include_directories(
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/../imgui
)

# Link libraries
target_link_libraries(gui_lib PRIVATE
    PkgConfig::SDL3
    PkgConfig::OPENGL
)

# Set include directories for ImGui
target_include_directories(gui_lib PUBLIC
    ${CMAKE_BINARY_DIR}/include
    ${CMAKE_BINARY_DIR}/src
)

# Set compile definitions
add_compile_definitions(
    IMGUI_IMPL_OPENGL_LOADER_GL3W
)

# Copy ImGui files to build directory
file(COPY 
    ${CMAKE_SOURCE_DIR}/imgui/imgui.h
    ${CMAKE_SOURCE_DIR}/imgui/imgui_internal.h
    DESTINATION ${CMAKE_BINARY_DIR}/include
)

# Copy ImGui implementation files to build directory
file(COPY 
    ${CMAKE_SOURCE_DIR}/imgui/imgui.cpp
    ${CMAKE_SOURCE_DIR}/imgui/imgui_demo.cpp
    ${CMAKE_SOURCE_DIR}/imgui/imgui_draw.cpp
    ${CMAKE_SOURCE_DIR}/imgui/imgui_tables.cpp
    ${CMAKE_SOURCE_DIR}/imgui/imgui_widgets.cpp
    ${CMAKE_SOURCE_DIR}/imgui/imgui_impl_sdl3.cpp
    ${CMAKE_SOURCE_DIR}/imgui/imgui_impl_opengl3.cpp
    DESTINATION ${CMAKE_BINARY_DIR}/src
)

# Set source file properties
set_source_files_properties(${IMGUI_SOURCES} PROPERTIES GENERATED TRUE)

# Copy ImGui resources
file(COPY 
    ${CMAKE_SOURCE_DIR}/imgui/misc/fonts
    ${CMAKE_SOURCE_DIR}/imgui/misc/cpp/imgui_stdlib.h
    ${CMAKE_SOURCE_DIR}/imgui/misc/cpp/imgui_stdlib.cpp
    DESTINATION ${CMAKE_CURRENT_BINARY_DIR}/Resources
)



# Add position-independent code flag for shared library
set_target_properties(gui_lib PROPERTIES POSITION_INDEPENDENT_CODE ON)

# Set include directories for ImGui
target_include_directories(gui_lib PUBLIC
    ${CMAKE_BINARY_DIR}/include
    ${CMAKE_BINARY_DIR}/src
)
