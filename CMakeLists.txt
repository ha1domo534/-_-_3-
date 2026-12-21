cmake_minimum_required(VERSION 3.21)

project(AttendanceTracker
    VERSION 1.0.0
    DESCRIPTION "Учёт и обработка сведений о посещаемости студентов"
    LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

option(ATTENDANCE_BUILD_TESTS "Собирать модульные тесты" ON)
option(ATTENDANCE_BUILD_SCREENSHOT_TOOL "Собирать утилиту снимков экрана для отчёта" OFF)

find_package(Qt6 6.4 REQUIRED COMPONENTS Core Gui Qml Quick QuickControls2 Sql Network)

if(ATTENDANCE_BUILD_TESTS)
    find_package(Qt6 6.4 REQUIRED COMPONENTS Test)
    enable_testing()
endif()

add_subdirectory(src)

if(ATTENDANCE_BUILD_TESTS)
    add_subdirectory(tests)
endif()

if(ATTENDANCE_BUILD_SCREENSHOT_TOOL)
    add_subdirectory(tools/screenshots)
endif()
