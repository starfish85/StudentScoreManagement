/**
 * @file    程序入口.cpp
 * @brief   学生成绩管理系统 —— 成员2 本地自测入口（临时文件）
 * @author  成员2（Qt 图形界面 + 文件持久化）
 *
 * 为什么单独放一个 程序入口.cpp？
 *   正式入口 main.cpp 由成员3 负责（负责串联 StatQuery 统计查询、Utils 工具函数与
 *   控制台/命令行参数等内容）。为了不占用 main.cpp 这个名字、不影响成员3 的交付，
 *   成员2 单独提供本文件用于"界面 + 持久化"的本地编译自测与截图。
 *
 * 本文件职责（只有三件事）：
 *   1. 创建 QApplication；
 *   2. 创建并显示 MainWindow（界面初始化后会自行从 students.txt 加载数据）；
 *   3. 进入事件循环。
 *
 * @note    TODO(交接)：成员3 的 main.cpp 交付后，请删除本文件，
 *          并同步从 CMakeLists.txt 与 StudentScoreManager.pro 的源文件清单中移除本文件。
 */
#include <QApplication>

#include "主窗口.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    MainWindow window;
    window.show();

    return app.exec();
}
