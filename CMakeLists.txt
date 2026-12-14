# 学生成绩管理系统 CMake 构建脚本
# C++17，Qt5 / Qt6 都能编（先找 Qt6，没有就用 Qt5）
#
# 源文件分工：
#   成员1：学生.h/.cpp、成绩管理.h/.cpp   数据模型和增删改查
#   成员2：主窗口.ui/.h/.cpp、文件读写.h/.cpp   Qt 界面和文件读写
#   临时：程序入口.cpp                    成员2 本地跑界面用的入口
#
# 成员3 交付 main.cpp、statquery、utils 之后：
#   1) 把 程序入口.cpp 从 PROJECT_SOURCES 里删掉（文件也一起删）；
#   2) 加入 main.cpp、statquery.cpp/.h、utils.cpp/.h；
#   3) 其它不用改，AUTOUIC 会自动处理 主窗口.ui。
cmake_minimum_required(VERSION 3.16)

project(StudentScoreManager LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# moc / uic / rcc 自动跑，主窗口.ui 会被 uic 生成 ui_主窗口.h
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)

message(STATUS "使用 Qt 版本: ${QT_VERSION}")

set(SRC_DIR ${CMAKE_CURRENT_SOURCE_DIR}/src)

set(PROJECT_SOURCES
    # 入口（成员3 的 main.cpp 交付后删掉这行）
    ${SRC_DIR}/程序入口.cpp

    # 成员2：界面
    ${SRC_DIR}/主窗口.cpp
    ${SRC_DIR}/主窗口.h
    ${SRC_DIR}/主窗口.ui

    # 成员2：文件读写
    ${SRC_DIR}/文件读写.cpp
    ${SRC_DIR}/文件读写.h

    # 成员1：数据模型和增删改查（内容别改）
    ${SRC_DIR}/学生.cpp
    ${SRC_DIR}/学生.h
    ${SRC_DIR}/成绩管理.cpp
    ${SRC_DIR}/成绩管理.h
)

add_executable(StudentScoreManager ${PROJECT_SOURCES})

target_include_directories(StudentScoreManager PRIVATE ${SRC_DIR})

target_link_libraries(StudentScoreManager PRIVATE Qt${QT_VERSION_MAJOR}::Widgets)

if(MSVC)
    # 源码是 UTF-8，而且 include 里写的是中文文件名（如 #include "学生.h"），
    # MSVC 默认按本地代码页解释源文件，不指定 /utf-8 会中文乱码甚至找不到头文件
    add_compile_options(/utf-8)
else()
    add_compile_options(-Wall -Wextra)
endif()

# 可执行文件直接放在构建目录根部：
# FileIO::defaultFilePath() 取的是"可执行文件同目录"，所以 students.txt 放在这里就能读到
set_target_properties(StudentScoreManager PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}
    RUNTIME_OUTPUT_DIRECTORY_DEBUG ${CMAKE_BINARY_DIR}
    RUNTIME_OUTPUT_DIRECTORY_RELEASE ${CMAKE_BINARY_DIR}
)
