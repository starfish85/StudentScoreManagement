/**
 * @file    主窗口.h
 * @brief   学生成绩管理系统 —— 主窗口类声明（成员2 负责）
 * @author  成员2（Qt 图形界面 + 文件持久化）
 *
 * 说明：
 *   本文件是界面层与数据层（成员1 的 ScoreManager / Student）的唯一交界。
 *   成员2 只调用成员1 的公开接口，不修改、也不依赖其内部实现：
 *
 *   ScoreManager（成员1 正式接口）
 *     bool addStudent(const Student &s);
 *     bool deleteStudent(const std::string &id);
 *     bool modifyStudent(const std::string &id, double m, double e, double a, double o);
 *     Student       &searchById(const std::string &id);   // 找不到抛 std::runtime_error
 *     Student       *findById(const std::string &id);     // 找不到返回 nullptr
 *     void           sortByAverage();                     // 排序 + 写名次
 *     const std::vector<Student> &getAll() const;
 *     int            size() const;
 *     void           clear();
 *     bool           exists(const std::string &id) const;
 *
 *   Student（成员1 正式接口）：全部为公有字段，无 getter / setter
 *     std::string id, name;
 *     double math, english, algo, os, average;
 *     int    rank;
 *     void updateAverage();
 */
#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QString>

#include <vector>

#include "成绩管理.h"   // 成员1 正式实现（src/成绩管理.h）
#include "学生.h"        // 成员1 正式实现（src/学生.h）

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

/**
 * @brief 主窗口：输入区 + 操作按钮 + 数据表格 + 状态栏
 */
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

protected:
    /**
     * @brief 关闭窗口时自动保存数据；保存失败时询问用户是否仍要退出
     */
    void closeEvent(QCloseEvent *event) override;

private slots:
    void clickAdd();              // 新增
    void clickDelete();           // 删除
    void clickModify();           // 修改
    void clickSearch();           // 按学号查找
    void clickSort();             // 排序展示
    void clickClearInput();       // 清空输入区
    void clickRefresh();          // 刷新（重新读盘）
    void clickClearDisplay();     // 清空显示（不影响内存与文件）
    void clickStat();             // 统计（成员3 预留）
    void clickAdvQuery();         // 高级查询（成员3 预留）
    void clickExport();           // 导出报表（成员3 预留）
    void onTableSelectionChanged();   // 表格选中行变化 -> 回填输入区

private:
    void initUi();                                       // 界面初始化与信号槽连接
    void loadFromDisk();                                 // 从数据文件加载到 m_manager
    bool saveToDisk();                                   // 把 m_manager 内容写回数据文件
    void refreshTable();                                 // 排序 + 重绘表格 + 更新状态栏
    void fillTable(const std::vector<Student> &list);    // 把列表铺到表格（8 列）
    bool collectInput(Student &out, QString &errMsg) const;   // 读取并校验输入区
    void clearInput();                                   // 清空输入区
    void selectRowById(const QString &id);               // 按学号在表格中定位并选中
    QString selectedStudentId() const;                   // 当前选中行的学号

    /**
     * @brief 成绩显示格式化：整数显示整数，非整数最多保留 2 位小数并去掉尾随 0
     *        四门成绩与平均分统一走本函数，保证界面显示风格一致
     */
    static QString formatScore(double value);

    Ui::MainWindow *ui;      // Qt Designer 生成的界面对象（主窗口.ui）
    ScoreManager m_manager;  // 成员1 的数据管理器（组合持有，随窗口析构）
    QString m_dataFile;      // 数据文件绝对路径（students.txt）
};

#endif // MAINWINDOW_H
