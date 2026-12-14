# CMakeLists.txt (repo root)
cmake_minimum_required(VERSION 3.16)
project(LTDT_26_27_PathGo LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Collect every .cpp under Source/src, re-checked on each build.
file(GLOB_RECURSE PATHGO_SOURCES CONFIGURE_DEPENDS
        ${CMAKE_CURRENT_SOURCE_DIR}/Source/src/*.cpp)

# The shared "kitchen": all modules compiled once.
add_library(pathgo_core STATIC ${PATHGO_SOURCES}
        Source/src/Scenario.cpp)
target_include_directories(pathgo_core PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/Source/include)

# The program: only main.cpp, plus the kitchen.
add_executable(LTDT_26_27_PathGo Source/app/main.cpp
        Source/include/Scenario.h)
target_link_libraries(LTDT_26_27_PathGo PRIVATE pathgo_core)
# Person D - the visualizer window (Win32 + GDI+). Windows only.
#   Source/src/Visualization.cpp  -> builds each frame (in pathgo_core)
#   Source/app_gui/*              -> paints it, animates it, handles input
if(WIN32)
    add_executable(PathGo_GUI WIN32
            Source/app_gui/main.cpp
            Source/app_gui/MazeRenderer.cpp
            Source/app_gui/Widgets.cpp
            Source/app_gui/Animator.cpp
            Source/app_gui/GdiplusInc.h
            Source/app_gui/Theme.h
            Source/app_gui/MazeRenderer.h
            Source/app_gui/Widgets.h
            Source/app_gui/Animator.h
            Source/include/Visualization.h)
    target_link_libraries(PathGo_GUI PRIVATE
            pathgo_core
            gdiplus
            comdlg32
            gdi32
            user32)
    target_compile_definitions(PathGo_GUI PRIVATE UNICODE _UNICODE)
    if(MSVC)
        target_compile_options(PathGo_GUI PRIVATE /utf-8)
    else()
        # MinGW: wWinMain entry point
        target_link_options(PathGo_GUI PRIVATE -municode)
    endif()
endif()