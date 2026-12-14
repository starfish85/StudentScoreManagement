/**
 * @file    文件读写.cpp
 * @brief   学生成绩管理系统 —— 文件持久化模块实现（成员2 负责）
 * @author  成员2（Qt 图形界面 + 文件持久化）
 *
 * 设计要点：
 *   1. 只做"内存列表 <-> 文本文件"的转换，不掺任何业务规则与界面逻辑；
 *   2. 编码统一 UTF-8：写入用 QString::toUtf8()，读取用 QString::fromUtf8()，
 *      刻意不使用 QTextStream::setCodec()（Qt6 已移除），因此 Qt5 / Qt6 共用一份代码；
 *   3. 逐行独立校验：坏数据只影响自己那一行，不会导致整个文件加载失败；
 *   4. 成绩为 double（与成员1 的 Student 公有字段一致），写文件时整数成绩写成整数。
 */
#include "文件读写.h"

#include <QCoreApplication>
#include <QFile>
#include <QRegularExpression>
#include <QStringList>

#include <vector>

namespace {

/// 数据文件每行必须包含的字段数：学号、姓名、高数、英语、算法、操作系统
const int kFieldCount = 6;

/// 四门成绩的合法区间（与界面 QDoubleSpinBox 的 0~100 一致）
const double kMinScore = 0.0;
const double kMaxScore = 100.0;

/// UTF-8 BOM（部分编辑器保存时会带上，读取时需要忽略）
const char kUtf8Bom[] = "\xEF\xBB\xBF";

/**
 * @brief 便捷写入错误信息（errMsg 允许为 nullptr）
 */
void setError(QString *errMsg, const QString &text)
{
    if (errMsg != nullptr) {
        *errMsg = text;
    }
}

} // namespace

QString FileIO::defaultFilePath()
{
    // 数据文件与可执行文件放在同一目录，便于拷贝整个 build 目录后直接运行
    return QCoreApplication::applicationDirPath() + QStringLiteral("/students.txt");
}

QString FileIO::formatScoreForFile(double value)
{
    // 先固定 1 位小数（88 -> "88.0"，85.5 -> "85.5"），整数再去掉尾随 ".0"，保持旧文件观感
    QString text = QString::number(value, 'f', 1);
    if (text.endsWith(QLatin1String(".0"))) {
        text.chop(2);
    }
    return text;
}

bool FileIO::saveToFile(const QString &path,
                        const std::vector<Student> &list,
                        QString *errMsg)
{
    if (path.isEmpty()) {
        setError(errMsg, QStringLiteral("保存失败：文件路径为空。"));
        return false;
    }

    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        setError(errMsg, QStringLiteral("保存失败：无法打开文件 %1（%2）。")
                             .arg(path, file.errorString()));
        return false;
    }

    // 先拼出完整内容再一次性写入，减少磁盘 IO 次数
    QByteArray buffer;
    for (const Student &s : list) {
        QString line;
        line += QString::fromStdString(s.id);   // 公有字段：学号
        line += QLatin1Char(',');
        line += QString::fromStdString(s.name); // 公有字段：姓名
        line += QLatin1Char(',');
        line += formatScoreForFile(s.math);     // 公有字段：高数
        line += QLatin1Char(',');
        line += formatScoreForFile(s.english);  // 公有字段：英语
        line += QLatin1Char(',');
        line += formatScoreForFile(s.algo);     // 公有字段：算法
        line += QLatin1Char(',');
        line += formatScoreForFile(s.os);       // 公有字段：操作系统
        buffer += line.toUtf8();
        buffer += '\n';
    }

    const qint64 written = file.write(buffer);
    file.flush();
    file.close();

    if (written != static_cast<qint64>(buffer.size())) {
        setError(errMsg, QStringLiteral("保存失败：数据未完整写入 %1。").arg(path));
        return false;
    }
    return true;
}

bool FileIO::loadFromFile(const QString &path,
                          std::vector<Student> &list,
                          QString *errMsg)
{
    list.clear();

    if (path.isEmpty()) {
        setError(errMsg, QStringLiteral("加载失败：文件路径为空。"));
        return false;
    }

    QFile file(path);
    if (!file.exists()) {
        // 首次运行本来就没有数据文件，按空数据处理，不算错误
        setError(errMsg, QStringLiteral("数据文件不存在（%1），按空数据启动。").arg(path));
        return false;
    }
    if (!file.open(QIODevice::ReadOnly)) {
        setError(errMsg, QStringLiteral("加载失败：无法打开文件 %1（%2），按空数据启动。")
                             .arg(path, file.errorString()));
        return false;
    }

    QByteArray raw = file.readAll();
    file.close();

    if (raw.startsWith(kUtf8Bom)) {
        raw.remove(0, static_cast<int>(sizeof(kUtf8Bom)) - 1);
    }

    const QString text = QString::fromUtf8(raw);
    const QStringList lines = text.split(QLatin1Char('\n'));

    QStringList skippedRows;   // 收集被跳过的行，最后统一提示，避免逐行弹窗

    for (int i = 0; i < lines.size(); ++i) {
        QString line = lines.at(i);
        if (line.endsWith(QLatin1Char('\r'))) {   // 兼容 Windows 换行
            line.chop(1);
        }
        if (line.trimmed().isEmpty()) {           // 1) 空行直接跳过，不提示
            continue;
        }

        const QStringList fields = splitFields(line);
        if (fields.size() != kFieldCount) {       // 2) 字段数不为 6
            skippedRows << QStringLiteral("第 %1 行：应有 %2 个字段，实际 %3 个，已跳过")
                               .arg(i + 1)
                               .arg(kFieldCount)
                               .arg(fields.size());
            continue;
        }

        const QString id = fields.at(0).trimmed();
        const QString name = fields.at(1).trimmed();
        if (id.isEmpty() || name.isEmpty()) {     // 3) 学号 / 姓名不能为空
            skippedRows << QStringLiteral("第 %1 行：学号或姓名为空，已跳过").arg(i + 1);
            continue;
        }

        // 4) 四门成绩按 double 解析并校验区间
        double scores[4] = { 0.0, 0.0, 0.0, 0.0 };
        bool rowValid = true;
        QString badReason;
        for (int k = 0; k < 4; ++k) {
            const QString cell = fields.at(2 + k).trimmed();
            bool ok = false;
            const double value = cell.toDouble(&ok);
            if (!ok) {
                rowValid = false;
                badReason = QStringLiteral("成绩「%1」不是有效数字").arg(cell);
                break;
            }
            if (value < kMinScore || value > kMaxScore) {
                rowValid = false;
                badReason = QStringLiteral("成绩「%1」不在 %2~%3 范围内")
                                .arg(cell)
                                .arg(kMinScore)
                                .arg(kMaxScore);
                break;
            }
            scores[k] = value;
        }
        if (!rowValid) {
            skippedRows << QStringLiteral("第 %1 行：%2，已跳过").arg(i + 1).arg(badReason);
            continue;
        }

        // 5) 组装 Student：公有字段直接赋值，再调用 updateAverage() 补齐平均分
        Student stu;
        stu.id = id.toStdString();
        stu.name = name.toStdString();
        stu.math = scores[0];
        stu.english = scores[1];
        stu.algo = scores[2];
        stu.os = scores[3];
        stu.updateAverage();     // 平均分由数据层负责计算，不落盘
        list.push_back(stu);
    }

    if (errMsg != nullptr) {
        if (!skippedRows.isEmpty()) {
            *errMsg = QStringLiteral("以下 %1 行数据不合法，已跳过：\n%2")
                          .arg(skippedRows.size())
                          .arg(skippedRows.join(QLatin1Char('\n')));
        } else {
            errMsg->clear();
        }
    }
    return true;
}

QStringList FileIO::splitFields(const QString &line)
{
    // 统一分隔符：中文逗号、制表符、全角空格一律视作英文逗号 / 半角空格
    QString normalized = line;
    normalized.replace(QChar(0xFF0C), QLatin1Char(','));   // ，
    normalized.replace(QChar(0x3000), QLatin1Char(' '));   // 全角空格
    normalized.replace(QLatin1Char('\t'), QLatin1Char(','));

    QStringList result;

    // 优先按逗号切分（标准格式）
    const QStringList commaParts = normalized.split(QLatin1Char(','));
    if (commaParts.size() >= kFieldCount) {
        for (const QString &part : commaParts) {
            const QString cell = part.trimmed();
            if (!cell.isEmpty()) {
                result << cell;
            }
        }
        return result;
    }

    // 没有足够的逗号时，退化为按空白切分（兼容手工敲的测试数据）
    const QStringList blankParts =
        normalized.split(QRegularExpression(QStringLiteral("\\s+")));
    for (const QString &part : blankParts) {
        const QString cell = part.trimmed();
        if (!cell.isEmpty()) {
            result << cell;
        }
    }
    return result;
}
