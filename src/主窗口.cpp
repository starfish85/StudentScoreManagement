/**
 * @file    主窗口.cpp
 * @brief   学生成绩管理系统 —— 主窗口实现（成员2 负责）
 * @author  成员2（Qt 图形界面 + 文件持久化）
 *
 * 与成员1 正式接口的对应关系（本文件所有对数据层的调用都只用下面这些）：
 *   m_manager.clear()                                   清空内存
 *   m_manager.addStudent(const Student &)               新增（学号重复 / 为空返回 false）
 *   m_manager.deleteStudent(const std::string &)        按学号删除（不存在返回 false）
 *   m_manager.modifyStudent(const std::string &, double, double, double, double)
 *                                                       按学号只改四门成绩
 *   m_manager.findById(const std::string &)             返回指针，找不到为 nullptr
 *   m_manager.searchById(const std::string &)           返回引用，找不到抛 std::runtime_error
 *   m_manager.sortByAverage()                           平均分降序 + 写入并列名次
 *   m_manager.getAll()                                  返回 const std::vector<Student> &
 *   m_manager.size()                                    学生人数
 *
 * 数据访问一律走 Student 的公有字段（id / name / math / english / algo / os / average / rank），
 * 成员1 的 Student 没有 getter / setter，因此本文件不出现任何 getId() / setMath() 之类的调用。
 */
#include "主窗口.h"
#include "ui_主窗口.h"

#include "文件读写.h"

#include <QCloseEvent>
#include <QDoubleSpinBox>
#include <QHeaderView>
#include <QMessageBox>
#include <QStringList>
#include <QTableWidgetItem>

#include <stdexcept>
#include <string>
#include <vector>

namespace {

/// 表格列数：学号、姓名、高数、英语、算法、操作系统、平均分、名次
const int kColumnCount = 8;

/// 表头文字（与 fillTable() 的列顺序严格一致）
const char *const kColumnHeaders[kColumnCount] = {
    "学号", "姓名", "高数", "英语", "算法", "操作系统", "平均分", "名次"
};

} // namespace

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , m_manager()
    , m_dataFile()
{
    ui->setupUi(this);
    initUi();

    m_dataFile = FileIO::defaultFilePath();
    loadFromDisk();     // 启动即加载数据文件
    refreshTable();     // 排序 + 显示
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::initUi()
{
    // ---------- 表格配置 ----------
    ui->tableWidget->setColumnCount(kColumnCount);

    QStringList headers;
    for (int i = 0; i < kColumnCount; ++i) {
        headers << QString::fromUtf8(kColumnHeaders[i]);
    }
    ui->tableWidget->setHorizontalHeaderLabels(headers);

    // 整行选择 + 单选 + 只读：编辑统一走上方输入区，避免"单元格里改了但内存没改"
    ui->tableWidget->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->tableWidget->setSelectionMode(QAbstractItemView::SingleSelection);
    ui->tableWidget->setEditTriggers(QAbstractItemView::NoEditTriggers);
    ui->tableWidget->verticalHeader()->setVisible(false);
    ui->tableWidget->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    ui->tableWidget->setAlternatingRowColors(true);

    // ---------- 成绩输入：QDoubleSpinBox（与成员1 的 double 成绩对齐） ----------
    // 0~100、1 位小数、步长 0.5；.ui 中已设置，这里再兜底一次，防止手工改 .ui 漏配
    QDoubleSpinBox *scoreEdits[4] = {
        ui->mathEdit, ui->englishEdit, ui->algorithmEdit, ui->osEdit
    };
    for (QDoubleSpinBox *box : scoreEdits) {
        box->setRange(0.0, 100.0);
        box->setDecimals(1);
        box->setSingleStep(0.5);
    }

    // ---------- 信号槽连接 ----------
    connect(ui->btnAdd, &QPushButton::clicked, this, &MainWindow::clickAdd);
    connect(ui->btnDelete, &QPushButton::clicked, this, &MainWindow::clickDelete);
    connect(ui->btnModify, &QPushButton::clicked, this, &MainWindow::clickModify);
    connect(ui->btnSearch, &QPushButton::clicked, this, &MainWindow::clickSearch);
    connect(ui->btnSort, &QPushButton::clicked, this, &MainWindow::clickSort);
    connect(ui->btnClearInput, &QPushButton::clicked, this, &MainWindow::clickClearInput);
    connect(ui->btnRefresh, &QPushButton::clicked, this, &MainWindow::clickRefresh);
    connect(ui->btnClearDisplay, &QPushButton::clicked, this, &MainWindow::clickClearDisplay);
    connect(ui->btnStat, &QPushButton::clicked, this, &MainWindow::clickStat);
    connect(ui->btnAdvQuery, &QPushButton::clicked, this, &MainWindow::clickAdvQuery);
    connect(ui->btnExport, &QPushButton::clicked, this, &MainWindow::clickExport);
    connect(ui->tableWidget, &QTableWidget::itemSelectionChanged,
            this, &MainWindow::onTableSelectionChanged);

    // ---------- 成员3 预留按钮：先禁用，避免误操作与"点了没反应" ----------
    ui->btnStat->setEnabled(false);
    ui->btnStat->setToolTip(QStringLiteral("待成员3 的 StatQuery 接入后启用"));
    ui->btnAdvQuery->setEnabled(false);
    ui->btnAdvQuery->setToolTip(QStringLiteral("待成员3 的 StatQuery 接入后启用"));
    ui->btnExport->setEnabled(false);
    ui->btnExport->setToolTip(QStringLiteral("待成员3 的 StatQuery 接入后启用"));
}

void MainWindow::loadFromDisk()
{
    m_manager.clear();

    std::vector<Student> loaded;
    QString message;
    const bool ok = FileIO::loadFromFile(m_dataFile, loaded, &message);

    // 逐条通过成员1 的 addStudent() 落入数据管理器，由其保证学号唯一
    for (const Student &stu : loaded) {
        m_manager.addStudent(stu);
    }

    if (!ok) {
        // 文件不存在 / 打不开：按空数据启动，只在状态栏轻提示
        ui->statusbar->showMessage(message.isEmpty()
                                       ? QStringLiteral("未找到数据文件，按空数据启动。")
                                       : message);
    } else if (!message.isEmpty()) {
        // 有脏数据行被跳过：弹窗汇总提示行号
        QMessageBox::warning(this, QStringLiteral("数据加载提示"), message);
    }
}

bool MainWindow::saveToDisk()
{
    QString errMsg;
    const bool ok = FileIO::saveToFile(m_dataFile, m_manager.getAll(), &errMsg);
    if (!ok) {
        QMessageBox::critical(this, QStringLiteral("保存失败"), errMsg);
        return false;
    }
    ui->statusbar->showMessage(QStringLiteral("数据已保存到：%1").arg(m_dataFile), 5000);
    return true;
}

void MainWindow::refreshTable()
{
    // 先排序（同时写入并列名次），再取列表、铺表格，保证"行顺序 / 平均分 / 名次"三者一致
    m_manager.sortByAverage();
    const std::vector<Student> &list = m_manager.getAll();
    fillTable(list);

    ui->statusbar->showMessage(QStringLiteral("共 %1 名学生，数据文件：%2")
                                   .arg(m_manager.size())
                                   .arg(m_dataFile));
}

void MainWindow::fillTable(const std::vector<Student> &list)
{
    ui->tableWidget->clearContents();
    ui->tableWidget->setRowCount(static_cast<int>(list.size()));

    for (int row = 0; row < static_cast<int>(list.size()); ++row) {
        const Student &s = list.at(static_cast<std::size_t>(row));

        // 公有字段直接读取；成绩与平均分统一走 formatScore() 保证显示口径一致
        const QStringList cells = QStringList()
            << QString::fromStdString(s.id)
            << QString::fromStdString(s.name)
            << formatScore(s.math)
            << formatScore(s.english)
            << formatScore(s.algo)
            << formatScore(s.os)
            << formatScore(s.average)
            << QString::number(s.rank);

        for (int col = 0; col < kColumnCount; ++col) {
            QTableWidgetItem *item = new QTableWidgetItem(cells.at(col));
            item->setTextAlignment((col >= 2) ? (Qt::AlignRight | Qt::AlignVCenter)
                                              : (Qt::AlignCenter));
            ui->tableWidget->setItem(row, col, item);
        }
    }
}

bool MainWindow::collectInput(Student &out, QString &errMsg) const
{
    const QString id = ui->idEdit->text().trimmed();
    const QString name = ui->nameEdit->text().trimmed();

    // ---------- 学号校验 ----------
    if (id.isEmpty()) {
        errMsg = QStringLiteral("【学号】不能为空，请填写后再提交。");
        return false;
    }
    if (id.contains(QLatin1Char(' ')) || id.contains(QLatin1Char(','))
        || id.contains(QChar(0xFF0C))) {
        errMsg = QStringLiteral("【学号】不能包含空格或逗号，当前值：%1").arg(id);
        return false;
    }

    // ---------- 姓名校验 ----------
    if (name.isEmpty()) {
        errMsg = QStringLiteral("【姓名】不能为空，请填写后再提交。");
        return false;
    }
    if (name.contains(QLatin1Char(',')) || name.contains(QChar(0xFF0C))
        || name.contains(QLatin1Char(' '))) {
        errMsg = QStringLiteral("【姓名】不能包含空格或逗号（会破坏数据文件的分隔格式），当前值：%1")
                     .arg(name);
        return false;
    }

    // ---------- 成绩校验：QDoubleSpinBox 本身限定了 0~100，这里再复查一遍做双保险 ----------
    struct ScoreItem {
        const QDoubleSpinBox *box;
        const char *label;
    };
    const ScoreItem items[4] = {
        { ui->mathEdit,      "高数" },
        { ui->englishEdit,   "英语" },
        { ui->algorithmEdit, "算法" },
        { ui->osEdit,        "操作系统" }
    };
    for (const ScoreItem &item : items) {
        const double value = item.box->value();
        if (value < 0.0 || value > 100.0) {
            errMsg = QStringLiteral("【%1】成绩必须在 0~100 之间，当前值：%2")
                         .arg(QString::fromUtf8(item.label))
                         .arg(formatScore(value));
            return false;
        }
    }

    // ---------- 组装 Student：公有字段赋值 + 计算平均分 ----------
    out.id = id.toStdString();
    out.name = name.toStdString();
    out.math = ui->mathEdit->value();
    out.english = ui->englishEdit->value();
    out.algo = ui->algorithmEdit->value();
    out.os = ui->osEdit->value();
    out.updateAverage();
    return true;
}

void MainWindow::clearInput()
{
    ui->idEdit->clear();
    ui->nameEdit->clear();
    ui->mathEdit->setValue(0.0);
    ui->englishEdit->setValue(0.0);
    ui->algorithmEdit->setValue(0.0);
    ui->osEdit->setValue(0.0);
    ui->idEdit->setFocus();
}

void MainWindow::selectRowById(const QString &id)
{
    for (int row = 0; row < ui->tableWidget->rowCount(); ++row) {
        QTableWidgetItem *item = ui->tableWidget->item(row, 0);
        if (item != nullptr && item->text() == id) {
            ui->tableWidget->selectRow(row);
            ui->tableWidget->setCurrentCell(row, 0);
            return;
        }
    }
}

QString MainWindow::selectedStudentId() const
{
    const int row = ui->tableWidget->currentRow();
    if (row < 0) {
        return QString();
    }
    QTableWidgetItem *item = ui->tableWidget->item(row, 0);
    return (item != nullptr) ? item->text() : QString();
}

QString MainWindow::formatScore(double value)
{
    // 先按 2 位小数渲染（88 -> "88.00"，85.5 -> "85.50"，85.55 -> "85.55"），
    // 再去掉尾随的 0 与孤立的小数点：整数显示整数、非整数最多 2 位
    QString text = QString::number(value, 'f', 2);
    while (text.endsWith(QLatin1Char('0'))) {
        text.chop(1);
    }
    if (text.endsWith(QLatin1Char('.'))) {
        text.chop(1);
    }
    return text;
}

void MainWindow::clickAdd()
{
    Student stu;
    QString errMsg;
    if (!collectInput(stu, errMsg)) {
        QMessageBox::warning(this, QStringLiteral("输入不合法"), errMsg);
        return;
    }

    if (!m_manager.addStudent(stu)) {
        QMessageBox::warning(this, QStringLiteral("新增失败"),
                             QStringLiteral("学号 %1 已存在，请核对后再提交。")
                                 .arg(QString::fromStdString(stu.id)));
        return;
    }

    refreshTable();
    selectRowById(QString::fromStdString(stu.id));
    ui->statusbar->showMessage(QStringLiteral("已新增学生：%1（%2）")
                                   .arg(QString::fromStdString(stu.name),
                                        QString::fromStdString(stu.id)),
                               5000);
}

void MainWindow::clickDelete()
{
    const QString id = selectedStudentId();
    if (id.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("提示"),
                                 QStringLiteral("请先在表格中选中要删除的学生行。"));
        return;
    }

    const QMessageBox::StandardButton ret = QMessageBox::question(
        this, QStringLiteral("删除确认"),
        QStringLiteral("确定要删除学号 %1 的学生记录吗？此操作不可撤销。").arg(id),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (ret != QMessageBox::Yes) {
        return;
    }

    if (!m_manager.deleteStudent(id.toStdString())) {
        QMessageBox::warning(this, QStringLiteral("删除失败"),
                             QStringLiteral("未找到学号 %1 对应的记录。").arg(id));
        return;
    }

    refreshTable();
    clearInput();
    ui->statusbar->showMessage(QStringLiteral("已删除学号 %1 的记录。").arg(id), 5000);
}

void MainWindow::clickModify()
{
    const QString oldId = selectedStudentId();
    if (oldId.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("提示"),
                                 QStringLiteral("请先在表格中选中要修改的学生行。"));
        return;
    }

    Student input;
    QString errMsg;
    if (!collectInput(input, errMsg)) {
        QMessageBox::warning(this, QStringLiteral("输入不合法"), errMsg);
        return;
    }

    // 成员1 的 modifyStudent() 签名：按学号定位，只更新四门成绩
    const std::string key = oldId.toStdString();
    if (!m_manager.modifyStudent(key, input.math, input.english, input.algo, input.os)) {
        QMessageBox::warning(this, QStringLiteral("修改失败"),
                             QStringLiteral("未找到学号 %1 对应的记录。").arg(oldId));
        return;
    }

    // 若用户连同学号/姓名一起改了，如实告知该接口不支持这两项，避免"改了没生效"的困惑
    const Student *current = m_manager.findById(key);
    if (current != nullptr
        && (QString::fromStdString(current->id) != input.id
            || QString::fromStdString(current->name) != input.name)) {
        QMessageBox::information(
            this, QStringLiteral("修改说明"),
            QStringLiteral("成员1 的 modifyStudent() 只按学号更新四门成绩，"
                           "学号与姓名不参与修改。\n如需改动学号或姓名，请先删除原记录再新增。"));
    }

    refreshTable();
    selectRowById(oldId);
    ui->statusbar->showMessage(QStringLiteral("已更新学号 %1 的四门成绩。").arg(oldId), 5000);
}

void MainWindow::clickSearch()
{
    const QString id = ui->idEdit->text().trimmed();
    if (id.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("提示"),
                                 QStringLiteral("请先在【学号】框中输入要查找的学号。"));
        ui->idEdit->setFocus();
        return;
    }

    const std::string key = id.toStdString();

    // 首选 findById()：找不到返回 nullptr，不抛异常，界面流程最稳（用于判空）
    const Student *found = m_manager.findById(key);
    if (found == nullptr) {
        // 这里保留一处 searchById() 的异常处理示例：
        // 成员1 的 searchById() 在找不到学号时抛 std::runtime_error，
        // 界面层必须兜住，否则异常会一路冒到事件循环里导致程序异常退出。
        // 实际业务判断仍以上面的 findById() 为准，本例仅用于演示"异常版接口"的用法。
        try {
            m_manager.searchById(key);
            ui->statusbar->showMessage(QStringLiteral("未找到学号 %1 的学生。").arg(id), 5000);
        } catch (const std::runtime_error &ex) {
            QMessageBox::information(
                this, QStringLiteral("查找结果"),
                QStringLiteral("未找到该学生：\n%1").arg(QString::fromUtf8(ex.what())));
        }
        return;
    }

    // 命中：表格定位高亮，同时回填输入区（并显示平均分与名次）
    selectRowById(id);
    ui->idEdit->setText(QString::fromStdString(found->id));
    ui->nameEdit->setText(QString::fromStdString(found->name));
    ui->mathEdit->setValue(found->math);
    ui->englishEdit->setValue(found->english);
    ui->algorithmEdit->setValue(found->algo);
    ui->osEdit->setValue(found->os);

    ui->statusbar->showMessage(
        QStringLiteral("已找到：%1（%2）平均分 %3，名次 %4")
            .arg(QString::fromStdString(found->name),
                 QString::fromStdString(found->id),
                 formatScore(found->average))
            .arg(found->rank),
        8000);
}

void MainWindow::clickSort()
{
    refreshTable();
    ui->statusbar->showMessage(QStringLiteral("已按平均分降序排列，并列成绩同名次。"), 5000);
}

void MainWindow::clickClearInput()
{
    clearInput();
    ui->statusbar->showMessage(QStringLiteral("输入区已清空。"), 3000);
}

void MainWindow::clickRefresh()
{
    const QMessageBox::StandardButton ret = QMessageBox::question(
        this, QStringLiteral("刷新确认"),
        QStringLiteral("刷新将重新读取数据文件，当前未保存的修改会被丢弃。是否继续？"),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (ret != QMessageBox::Yes) {
        return;
    }

    loadFromDisk();
    refreshTable();
    ui->statusbar->showMessage(QStringLiteral("已重新加载数据文件。"), 5000);
}

void MainWindow::clickClearDisplay()
{
    // 只清表格显示，不动内存数据、不动文件
    ui->tableWidget->clearContents();
    ui->tableWidget->setRowCount(0);
    ui->statusbar->showMessage(
        QStringLiteral("表格显示已清空（内存数据与数据文件未受影响），点【刷新】可恢复显示。"),
        8000);
}

// ---------------------------------------------------------------------------
// 以下三个槽函数由成员3 接入 StatQuery 后实现，当前仅作占位提示
// ---------------------------------------------------------------------------
void MainWindow::clickStat()
{
    // TODO(成员3)：调用 StatQuery 计算最高分 / 最低分 / 平均分 / 及格率 / 分数段分布
    //              数据来源：m_manager.getAll()（const std::vector<Student> &）
    QMessageBox::information(this, QStringLiteral("统计"),
                             QStringLiteral("统计功能待成员3 的 StatQuery 接入后启用。"));
}

void MainWindow::clickAdvQuery()
{
    // TODO(成员3)：按分数区间 / 姓名模糊 / 及格与否组合筛选，
    //              结果可直接复用本类的 fillTable(const std::vector<Student> &) 铺到表格
    QMessageBox::information(this, QStringLiteral("高级查询"),
                             QStringLiteral("高级查询功能待成员3 的 StatQuery 接入后启用。"));
}

void MainWindow::clickExport()
{
    // TODO(成员3)：用 QFileDialog::getSaveFileName 选路径，调用 StatQuery / Utils 导出 CSV 或 TXT
    QMessageBox::information(this, QStringLiteral("导出报表"),
                             QStringLiteral("导出报表功能待成员3 的 StatQuery 接入后启用。"));
}

void MainWindow::onTableSelectionChanged()
{
    const QString id = selectedStudentId();
    if (id.isEmpty()) {
        return;
    }

    // 选中行回填：用 findById() 取指针，找不到就静默忽略（表格与内存短暂不同步时不炸）
    const Student *stu = m_manager.findById(id.toStdString());
    if (stu == nullptr) {
        return;
    }

    ui->idEdit->setText(QString::fromStdString(stu->id));
    ui->nameEdit->setText(QString::fromStdString(stu->name));
    ui->mathEdit->setValue(stu->math);
    ui->englishEdit->setValue(stu->english);
    ui->algorithmEdit->setValue(stu->algo);
    ui->osEdit->setValue(stu->os);

    ui->statusbar->showMessage(
        QStringLiteral("当前选中：%1（%2）平均分 %3，名次 %4")
            .arg(QString::fromStdString(stu->name),
                 QString::fromStdString(stu->id),
                 formatScore(stu->average))
            .arg(stu->rank),
        5000);
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    if (saveToDisk()) {
        event->accept();
        return;
    }

    // 保存失败：不静默丢数据，交由用户决定
    const QMessageBox::StandardButton ret = QMessageBox::question(
        this, QStringLiteral("保存失败"),
        QStringLiteral("数据未能写入文件，仍要退出吗？\n未保存的修改将会丢失。"),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (ret == QMessageBox::Yes) {
        event->accept();
    } else {
        event->ignore();
    }
}
