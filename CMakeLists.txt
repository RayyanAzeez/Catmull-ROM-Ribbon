cmake_minimum_required(VERSION 3.24)
project(SplineRibbon LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Link the MSVC runtime statically (for GLFW too), so the .exe runs on a PC
# without the Visual C++ Redistributable installed.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

# --- GLFW (window + OpenGL context) -------------------------------------------
# Uses an installed GLFW if CMake can find one, otherwise downloads the 3.4
# release at configure time.
include(FetchContent)
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_INSTALL OFF CACHE BOOL "" FORCE)
FetchContent_Declare(
    glfw
    URL https://github.com/glfw/glfw/releases/download/3.4/glfw-3.4.zip
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    FIND_PACKAGE_ARGS 3.3 NAMES glfw3
)
FetchContent_MakeAvailable(glfw)

# --- Application -----------------------------------------------------------------
add_executable(spline_ribbon
    src/main.cpp
    src/App.cpp
    src/CatmullRomSpline.cpp
    src/RibbonMesh.cpp
    src/PointLoader.cpp
    src/GpuResources.cpp
    src/GLApi.cpp
    src/stb_impl.cpp
)
target_include_directories(spline_ribbon PRIVATE src third_party/stb)
target_link_libraries(spline_ribbon PRIVATE glfw)

if(MSVC)
    target_compile_options(spline_ribbon PRIVATE /W4 /permissive- /utf-8)
    target_compile_definitions(spline_ribbon PRIVATE _CRT_SECURE_NO_WARNINGS NOMINMAX)
    set_source_files_properties(src/stb_impl.cpp PROPERTIES COMPILE_OPTIONS "/W0")
    set_property(DIRECTORY PROPERTY VS_STARTUP_PROJECT spline_ribbon)
    # Run from the project folder inside Visual Studio, with the sample inputs.
    set_target_properties(spline_ribbon PROPERTIES
        VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
        VS_DEBUGGER_COMMAND_ARGUMENTS "data/points.txt data/road.png 0.6")
else()
    target_compile_options(spline_ribbon PRIVATE -Wall -Wextra -Wpedantic)
    set_source_files_properties(src/stb_impl.cpp PROPERTIES COMPILE_OPTIONS "-w")
endif()
