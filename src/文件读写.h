/**
 * @file    文件读写.h
 * @brief   学生成绩管理系统 —— 文件持久化模块（成员2 负责）
 * @author  成员2（Qt 图形界面 + 文件持久化）
 *
 * 模块职责：
 *   1. 把内存中的学生列表 std::vector<Student> 按约定文本格式写入磁盘；
 *   2. 从磁盘读取文本文件并还原为 std::vector<Student>，要求具备容错能力：
 *      - 跳过空行；
 *      - 字段数量不为 6 的行被忽略，并记录行号；
 *      - 成绩字段非法（非数值或不在 0~100 范围内）的行被忽略，并记录行号；
 *      - 文件不存在 / 无法打开时返回 false，不抛异常、不崩溃，界面按"暂无数据"处理。
 *
 * 文件格式（UTF-8 编码，每行一条记录，写出时用英文逗号分隔；读取时兼容其它分隔符）：
 *      学号,姓名,高数,英语,算法,操作系统
 *      2023001,张三,88,90,85.5,92
 *
 * 成绩字段说明（与成员1 正式接口对齐后）：
 *   - Student 的四门成绩为 double，写文件时统一用 QString::number(v, 'f', 1) 生成一位小数，
 *     若小数部分为 .0 则去掉尾随 ".0"，使整数成绩仍写成整数（88.0 → "88"）、
 *     半整数写成 1 位小数（85.5 → "85.5"），既便于人工阅读也兼容既有数据文件；
 *   - 读取时按 double 解析并校验落在 0~100 区间，允许整数与小数两种写法。
 *
 * @note 本文件通过 Student 的公有成员（id / name / math / english / algo / os）访问数据，
 *       不依赖 ScoreManager，不含任何界面代码，可独立复用与单元测试。
 */
#ifndef FILEIO_H
#define FILEIO_H

#include <QString>
#include <QStringList>
#include <vector>

#include "学生.h"

/**
 * @brief 文件持久化工具类（纯静态工具类，禁止实例化）
 */
class FileIO
{
public:
    /**
     * @brief 获取默认数据文件路径（可执行文件同目录下的 students.txt）
     * @return 绝对路径字符串
     */
    static QString defaultFilePath();

    /**
     * @brief 保存学生列表到文本文件
     * @param path   目标文件路径（绝对或相对路径）
     * @param list   待保存的学生列表（与 ScoreManager::getAll() 的返回类型一致）
     * @param errMsg 失败时写入错误描述，允许传 nullptr
     * @return true 保存成功；false 保存失败（原因见 errMsg）
     */
    static bool saveToFile(const QString &path,
                           const std::vector<Student> &list,
                           QString *errMsg = nullptr);

    /**
     * @brief 从文本文件加载学生列表
     * @param path   源文件路径
     * @param list   输出参数：解析出的学生列表（函数入口会先清空）
     * @param errMsg 提示信息：文件不存在 / 打开失败的原因，或"第 N 行被跳过"的明细
     * @return true  文件存在且读取流程完成（可能有若干非法行被跳过，明细见 errMsg）；
     *         false 文件不存在或无法打开（此时 list 为空）
     *
     * @note 每条记录读取成功后都会调用 Student::updateAverage() 补齐平均分；
     *       名次由 ScoreManager::sortByAverage() 在界面刷新时统一计算并写入。
     */
    static bool loadFromFile(const QString &path,
                             std::vector<Student> &list,
                             QString *errMsg = nullptr);

private:
    FileIO();   // 纯工具类，禁止实例化

    /**
     * @brief 把一行文本切分为字段
     *        同时兼容：英文逗号、中文逗号、半角空格、制表符、全角空格
     */
    static QStringList splitFields(const QString &line);

    /**
     * @brief 把 double 成绩格式化为写盘文本
     *        规则：保留 1 位小数；若小数部分为 .0 则去掉，使整数成绩写成整数
     */
    static QString formatScoreForFile(double value);
};

#endif // FILEIO_H
