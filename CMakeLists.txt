cmake_minimum_required(VERSION 3.16)

project(MiniCAD2D VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets)

set(PROJECT_SOURCES
    MiniCAD2D/main.cpp
    MiniCAD2D/UI/MainWindow.h
    MiniCAD2D/UI/MainWindow.cpp
    MiniCAD2D/UI/Dashboard.h
    MiniCAD2D/UI/Dashboard.cpp
    MiniCAD2D/UI/Workspace.h
    MiniCAD2D/UI/Workspace.cpp
)

add_executable(MiniCAD2D WIN32 ${PROJECT_SOURCES})

target_include_directories(MiniCAD2D PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/MiniCAD2D
)

target_link_libraries(MiniCAD2D PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
)

if(MSVC)
    target_compile_options(MiniCAD2D PRIVATE /W4 /utf-8)
else()
    target_compile_options(MiniCAD2D PRIVATE -Wall -Wextra)
endif()
