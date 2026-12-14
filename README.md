# 学生成绩管理系统

课程设计作业，用 C++17 和 Qt 写的学生成绩管理程序。可以录入、删除、修改学生成绩，按学号查人，按平均分排序并显示名次，数据存在同目录的 `students.txt` 里，关窗口自动保存。

## 怎么编译运行

先装好 Qt（5.12 以上，要带 Widgets 模块），再选下面一种方式。

CMake：

```
cd student-score-system
cmake -S . -B build -DCMAKE_PREFIX_PATH="C:/Qt/5.15.2/msvc2019_64"
cmake --build build --config Release
.\build\Release\StudentScoreManager.exe
```

qmake：

```
cd student-score-system
qmake StudentScoreManager.pro
mingw32-make -j4
```

Qt Creator 也可以直接打开 `CMakeLists.txt` 或 `StudentScoreManager.pro`，选好 Kit 点运行。

`CMAKE_PREFIX_PATH` 换成自己电脑上 Qt 的安装路径。源码是 UTF-8，文件名和 include 都是中文，所以 CMake 和 .pro 里都给 MSVC 加了 `/utf-8`，不加会乱码。

## 目录里的文件

```
student-score-system/
├── CMakeLists.txt              # 构建脚本
├── StudentScoreManager.pro     # qmake 工程
├── README.md
├── data/students_示例.txt       # 8 条示例数据，复制成 students.txt 就能用
├── docs/
│   ├── 使用说明.md
│   ├── 接口约定.md
│   └── images/                 # 界面截图放这里
└── src/
    ├── 学生.h / 学生.cpp                    # 学生类，存学号姓名和四门成绩
    ├── 成绩管理.h / 成绩管理.cpp              # 增删改查、排序、名次
    ├── 主窗口.ui / 主窗口.h / 主窗口.cpp       # 界面和交互
    ├── 文件读写.h / 文件读写.cpp              # 读写 students.txt
    └── 程序入口.cpp                         # 临时入口，成员3 的 main.cpp 来了就删
```

首次运行前把示例数据复制到可执行文件旁边：

```
copy data\students_示例.txt .\build\Release\students.txt
```

不复制也能跑，就是表格空的。

## 三个人各写了什么

成员1 写数据层：`src/学生.h`、`src/学生.cpp`、`src/成绩管理.h`、`src/成绩管理.cpp`。

成员2 写界面和文件：`src/主窗口.ui`、`src/主窗口.h`、`src/主窗口.cpp`、`src/文件读写.h`、`src/文件读写.cpp`，以及临时入口 `src/程序入口.cpp`。

成员3 写统计和导出：`src/main.cpp`、`src/statquery.h`、`src/statquery.cpp`、`src/utils.h`、`src/utils.cpp`，还没交。

## 还缺什么

1. 成员3 的 `main.cpp`、`statquery.h/.cpp`、`utils.h/.cpp`。交上来之后删掉 `src/程序入口.cpp`，同时把它从 `CMakeLists.txt` 和 `.pro` 的源文件列表里去掉。
2. 【统计】【高级查询】【导出报表】三个按钮现在是灰的，等成员3 的代码接上再打开。
3. 界面截图还没截，放到 `docs/images/` 下。
4. 程序没有在本机编译过（这台电脑没装 Qt），只做了静态检查，实际编译请在装了 Qt 的机器上跑一遍。
