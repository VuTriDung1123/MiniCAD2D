cmake_minimum_required(VERSION 3.16)

project(MiniCAD2D VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets)

set(CORE_SOURCES
    MiniCAD2D/Core/Matrix3x3.h
    MiniCAD2D/Core/Matrix3x3.cpp
    MiniCAD2D/Core/Shape.h
    MiniCAD2D/Core/Shape.cpp
    MiniCAD2D/Core/Line.h
    MiniCAD2D/Core/Line.cpp
    MiniCAD2D/Core/Rectangle.h
    MiniCAD2D/Core/Rectangle.cpp
    MiniCAD2D/Core/Circle.h
    MiniCAD2D/Core/Circle.cpp
    MiniCAD2D/Core/Polygon.h
    MiniCAD2D/Core/Polygon.cpp
    MiniCAD2D/Core/ShapeFactory.h
    MiniCAD2D/Core/ShapeFactory.cpp
    MiniCAD2D/Core/Layer.h
    MiniCAD2D/Core/Layer.cpp
    MiniCAD2D/Core/Document.h
    MiniCAD2D/Core/Document.cpp
)

set(COMMAND_SOURCES
    MiniCAD2D/Commands/ICommand.h
    MiniCAD2D/Commands/HistoryManager.h
    MiniCAD2D/Commands/HistoryManager.cpp
    MiniCAD2D/Commands/AddShapeCommand.h
    MiniCAD2D/Commands/AddShapeCommand.cpp
    MiniCAD2D/Commands/DeleteShapeCommand.h
    MiniCAD2D/Commands/DeleteShapeCommand.cpp
    MiniCAD2D/Commands/TransformShapeCommand.h
    MiniCAD2D/Commands/TransformShapeCommand.cpp
    MiniCAD2D/Commands/ModifyStyleCommand.h
    MiniCAD2D/Commands/ModifyStyleCommand.cpp
)

set(IO_SOURCES
    MiniCAD2D/IO/JsonSerializer.h
    MiniCAD2D/IO/JsonSerializer.cpp
    MiniCAD2D/IO/ProjectManager.h
    MiniCAD2D/IO/ProjectManager.cpp
)

set(UI_SOURCES
    MiniCAD2D/UI/MainWindow.h
    MiniCAD2D/UI/MainWindow.cpp
    MiniCAD2D/UI/Dashboard.h
    MiniCAD2D/UI/Dashboard.cpp
    MiniCAD2D/UI/Workspace.h
    MiniCAD2D/UI/Workspace.cpp
    MiniCAD2D/UI/ThemeManager.h
    MiniCAD2D/UI/ThemeManager.cpp
    MiniCAD2D/UI/PropertiesPanel.h
    MiniCAD2D/UI/PropertiesPanel.cpp
    MiniCAD2D/UI/LayersPanel.h
    MiniCAD2D/UI/LayersPanel.cpp
    MiniCAD2D/UI/ShapeGraphicsItem.h
    MiniCAD2D/UI/ShapeGraphicsItem.cpp
    MiniCAD2D/UI/CadCanvasView.h
    MiniCAD2D/UI/CadCanvasView.cpp
    MiniCAD2D/UI/States/ICanvasState.h
    MiniCAD2D/UI/States/SelectState.h
    MiniCAD2D/UI/States/SelectState.cpp
    MiniCAD2D/UI/States/TransformState.h
    MiniCAD2D/UI/States/TransformState.cpp
    MiniCAD2D/UI/States/DrawLineState.h
    MiniCAD2D/UI/States/DrawLineState.cpp
    MiniCAD2D/UI/States/DrawRectState.h
    MiniCAD2D/UI/States/DrawRectState.cpp
    MiniCAD2D/UI/States/DrawCircleState.h
    MiniCAD2D/UI/States/DrawCircleState.cpp
    MiniCAD2D/UI/States/DrawPolygonState.h
    MiniCAD2D/UI/States/DrawPolygonState.cpp
)

add_executable(MiniCAD2D WIN32
    MiniCAD2D/main.cpp
    ${CORE_SOURCES}
    ${COMMAND_SOURCES}
    ${IO_SOURCES}
    ${UI_SOURCES}
)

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

option(MINICAD_BUILD_TESTS "Build Core, Commands, and IO unit tests" ON)
if(MINICAD_BUILD_TESTS)
    enable_testing()
    add_executable(MiniCAD2D_CoreTests
        tests/CoreTests.cpp
        ${CORE_SOURCES}
        ${COMMAND_SOURCES}
        ${IO_SOURCES}
    )
    target_include_directories(MiniCAD2D_CoreTests PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/MiniCAD2D
    )
    target_link_libraries(MiniCAD2D_CoreTests PRIVATE
        Qt6::Core
        Qt6::Gui
    )
    if(MSVC)
        target_compile_options(MiniCAD2D_CoreTests PRIVATE /W4 /utf-8)
    else()
        target_compile_options(MiniCAD2D_CoreTests PRIVATE -Wall -Wextra)
    endif()
    add_test(NAME CoreTests COMMAND MiniCAD2D_CoreTests)
endif()
