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

// 前向声明（避免头文件包含循环）
class WaveformDrawer;
class UDPAnalyzer;
class SerialAnalyzer;
class QTabWidget;

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void onAddRecord();
    void onDeleteRecord();
    void onRefreshTable();
    void onSaveChanges();
    void onTabChanged(int index);
    void onWaveformDataGenerated(const QVector<int>& data, int bitWidth);
    void onUDPSignalReceived(const QByteArray& data);
    void onSerialDataReceived(const QByteArray& data);
    void onViewDatabaseButton_clicked();
    void refreshTableView();

private:
    void setupUI();
    void setupConnections();
    void setupMenuBar();
    void setupToolBar();
    void setupStatusBar();

private:
    Ui::MainWindow *ui;
    QTabWidget *m_tabWidget;

    // 功能模块指针
    WaveformDrawer *m_waveformDrawer;
    UDPAnalyzer *m_udpAnalyzer;
    SerialAnalyzer *m_serialAnalyzer;
    QTableView *m_tableView;
    QSqlTableModel *m_tableModel;
    void setupDatabaseView();
    void createDatabaseView();
    void addDatabaseActions();
};

#endif // MAINWINDOW_H
