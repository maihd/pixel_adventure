cmake_minimum_required(VERSION 3.18)
project(pixel_adventure)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(SRC_DIR src)
set(LIBS_DIR libs)

set(BUILD_SHARED_LIBS OFF)
set(SDL_SHARED OFF)
set(SDL_STATIC ON)

set(SDLIMAGE_VENDORED ON)

set(SDLIMAGE_AVIF OFF)	# disable formats we don't use to make the build faster and smaller.

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/$<CONFIGURATION>")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/$<CONFIGURATION>")

# Append higher-level GDB flags for Debug configurations
if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    add_compile_options(-g3)
endif()

add_subdirectory(libs/SDL3 EXCLUDE_FROM_ALL)
add_subdirectory(libs/SDL3_image EXCLUDE_FROM_ALL)

add_definitions(
    # -DCIMGUI_USE_SDL3
    # -DCIMGUI_USE_SDLRENDERER3
    # -DIMGUI_ENABLE_FREETYPE
)

file(GLOB HEADERS
    
    libs/imgui/imconfig.h
)

file(GLOB SOURCES
    ${SRC_DIR}/Main.cpp
    ${SRC_DIR}/Application.cpp

    ${SRC_DIR}/Framework/*.cpp
    ${SRC_DIR}/Misc/*.c
    ${SRC_DIR}/Misc/*.cpp
    ${SRC_DIR}/Text/*.cpp
    ${SRC_DIR}/Game/*.cpp
    ${SRC_DIR}/Graphics/*.cpp
    ${SRC_DIR}/Native/*.cpp
    ${SRC_DIR}/Functional/*.cpp
    ${SRC_DIR}/ThirdPartyImpl/*.cpp

    3rd_party/glad/src/glad.c

    libs/imgui/imgui.cpp
    libs/imgui/imgui_demo.cpp
    libs/imgui/imgui_draw.cpp
    libs/imgui/imgui_tables.cpp
    libs/imgui/imgui_widgets.cpp
)

add_executable(pixel_adventure ${SOURCES})
target_include_directories(pixel_adventure PRIVATE ${SRC_DIR} 
    libs 
    libs/vectormath/include 
    libs/imgui 
    libs/imgui/backends

    3rd_party
    3rd_party/glad/include
)

target_link_directories(pixel_adventure PRIVATE SDL3::SDL3-static SDL3_image::SDL3_image)
# target_link_libraries(pixel_adventure PUBLIC m)

target_link_libraries(pixel_adventure PRIVATE SDL3::SDL3-static SDL3_image::SDL3_image stdc++)