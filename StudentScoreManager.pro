# 学生成绩管理系统 qmake 工程（备用，Qt Creator 可以直接打开）
# 推荐用 CMakeLists.txt，这个文件只是怕老师机器上只认 qmake
#
# 源文件分工：
#   成员1：学生.h/.cpp、成绩管理.h/.cpp
#   成员2：主窗口.ui/.h/.cpp、文件读写.h/.cpp
#   临时：程序入口.cpp（成员3 的 main.cpp 交付后删掉）
#
# 成员3 交付后：SOURCES 里删掉 程序入口.cpp，加入 main.cpp/statquery.cpp/utils.cpp，
#              HEADERS 里加入 statquery.h/utils.h。

QT += core gui
greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

TEMPLATE = app
TARGET   = StudentScoreManager

CONFIG += c++17
CONFIG -= app_bundle

# 源码是 UTF-8，include 里写的是中文文件名，MSVC 不加 /utf-8 会乱码
win32-msvc*: QMAKE_CXXFLAGS += /utf-8

DEFINES += QT_DEPRECATED_WARNINGS

INCLUDEPATH += $$PWD/src

SOURCES += \
    src/程序入口.cpp \
    src/主窗口.cpp \
    src/文件读写.cpp \
    src/学生.cpp \
    src/成绩管理.cpp

HEADERS += \
    src/主窗口.h \
    src/文件读写.h \
    src/学生.h \
    src/成绩管理.h

FORMS += \
    src/主窗口.ui
