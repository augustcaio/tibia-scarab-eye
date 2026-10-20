cmake_minimum_required(VERSION 3.20)
project(tibia-scarab-eye-linux VERSION 0.3.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Test)

enable_testing()
add_subdirectory(src/core)
add_subdirectory(tests)

option(TSE_BUILD_APP "Compila o aplicativo (precisa de KDE/Wayland, PipeWire e layer-shell)" ON)
if(TSE_BUILD_APP)
    add_subdirectory(src/app)
endif()

add_executable(probe_frame tools/probe_frame.cpp)
target_link_libraries(probe_frame PRIVATE tse_core)
