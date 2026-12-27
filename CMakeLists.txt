cmake_minimum_required(VERSION 3.20)

project(QermX
    VERSION 0.1.0
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)
find_package(PkgConfig REQUIRED)

pkg_check_modules(VTERM REQUIRED IMPORTED_TARGET vterm)

qt_add_executable(qermx
    src/main.cpp

    src/TitleBar.hpp
    src/TitleBar.cpp

    src/TerminalWidget.hpp
    src/TerminalWidget.cpp
    src/TerminalWidgetRendering.cpp
)

target_link_libraries(qermx
    PRIVATE
        Qt6::Widgets
        PkgConfig::VTERM
        util
)