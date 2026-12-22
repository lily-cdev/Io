cmake_minimum_required(VERSION 3.16)
project(io LANGUAGES C)

set(CMAKE_C_STANDARD 23)
set(CMAKE_C_STANDARD_REQUIRED ON)

if(NOT CMAKE_C_COMPILER)
    message(FATAL_ERROR "compiler (C) failed to initialise :(")
endif()

add_subdirectory(raylib)
add_subdirectory(box2d)

add_executable(io
    src/core.c
    src/definitions.c
    src/generation.c
    src/input.c
    src/menus.c
)

target_include_directories(io PRIVATE include packed)

target_link_libraries(io PRIVATE raylib box2d)