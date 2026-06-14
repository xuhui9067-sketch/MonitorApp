cmake_minimum_required(VERSION 3.16)
project(Monitor_Center_Platform LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

if(MSVC)
    add_compile_options("/utf-8")
endif()

# ==========================================
# 引入 Qt6 核心库：新增了 Sql 模块用于持久化
# ==========================================
find_package(Qt6 COMPONENTS Core Gui Widgets Sql REQUIRED)

# ==========================================
# 引入 OpenCV
# ==========================================
find_package(OpenCV REQUIRED)
include_directories(${OpenCV_INCLUDE_DIRS})

set(SOURCES
    main.cpp
    MainWindow.cpp
    MainWindow.h
    MainWindow.ui
)

add_executable(${PROJECT_NAME} ${SOURCES}
    cameraworkerthread.h cameraworkerthread.cpp
    databasemanager.h databasemanager.cpp
    style.qss)

# 链接库
target_link_libraries(${PROJECT_NAME} PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::Sql
    ${OpenCV_LIBS}
)
