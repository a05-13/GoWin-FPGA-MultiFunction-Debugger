#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QLabel>
#include <QStatusBar>
#include <QTabWidget>
#include <QTableView>
#include <QSqlTableModel>
#include <QToolBar>
#include <QAction>
#include <QMessageBox>
#include <QDateTime>

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

// 前向声明
class WaveformDrawer;
class UDPAnalyzer;
class SerialAnalyzer;
class DatabaseViewer;  // 新增数据库查看器类

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    // 数据库操作槽函数
    void onAddRecord();
    void onDeleteRecord();
    void onRefreshTable();
    void onSaveChanges();
    void onViewDatabaseButtonClicked();  // 重命名以保持一致性

    // 标签页和功能模块槽函数
    void onTabChanged(int index);
    void onWaveformDataGenerated(const QVector<int>& data, int bitWidth);
    void onUDPSignalReceived(const QByteArray& data);
    void onSerialDataReceived(const QByteArray& data);

    void generateTestWaveforms();

private:
    void setupUI();
    void setupConnections();
    void setupDatabaseView();
    void createDatabaseView();
    void addDatabaseActions();
    void refreshTableView();

private:
    Ui::MainWindow *ui;
    QTabWidget *m_tabWidget;

    // 功能模块指针
    WaveformDrawer *m_waveformDrawer;
    UDPAnalyzer *m_udpAnalyzer;
    SerialAnalyzer *m_serialAnalyzer;
    DatabaseViewer *m_databaseViewer;  // 新增数据库查看器

    // 数据库相关成员
    QTableView *m_tableView;
    QSqlTableModel *m_tableModel;

    // UI组件
    QToolBar *m_mainToolBar;
    QStatusBar *m_statusBar;
};

#endif // MAINWINDOW_H
