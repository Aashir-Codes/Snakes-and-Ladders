cmake_minimum_required(VERSION 3.16)
project(SnakesAndLadders CXX)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# --- Find Raylib, or download it if it isn't installed --------------------
find_package(raylib QUIET)

if (NOT raylib_FOUND)
    include(FetchContent)
    FetchContent_Declare(
        raylib
        GIT_REPOSITORY https://github.com/raysan5/raylib.git
        GIT_TAG 5.5            # a stable release tag
    )
    set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(raylib)
endif()

# --- GUI game (Raylib) ----------------------------------------------------
add_executable(snakes_ladders main.cpp game.cpp)
target_link_libraries(snakes_ladders raylib)

# Platform-specific system libraries raylib needs.
if (APPLE)
    target_link_libraries(snakes_ladders
        "-framework IOKit" "-framework Cocoa" "-framework OpenGL")
elseif (UNIX)
    target_link_libraries(snakes_ladders m pthread dl rt X11 GL)
endif()

# --- Console test driver (no Raylib) --------------------------------------
add_executable(snakes_console final.cpp game.cpp)

# --- Copy the board data next to the executables so they load at runtime --
foreach(f Snakes.txt Ladders.txt)
    configure_file(${CMAKE_SOURCE_DIR}/${f} ${CMAKE_BINARY_DIR}/${f} COPYONLY)
endforeach()

# --- Copy the resources folder (font + sounds) next to the executable -----
add_custom_command(TARGET snakes_ladders POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_SOURCE_DIR}/resources
            ${CMAKE_BINARY_DIR}/resources)
