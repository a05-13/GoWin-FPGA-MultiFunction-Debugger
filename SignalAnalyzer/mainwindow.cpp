#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "waveformdrawer.h"
#include "udpanalyzer.h"
#include "serialanalyzer.h"

#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>
#include <QHeaderView>
#include <QTabWidget>
#include <QStatusBar>
#include <QLabel>
#include <QMessageBox>
#include <QSqlRecord>
#include <QTableView>
#include <QToolBar>
#include <QAction>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , m_tabWidget(new QTabWidget(this))
    , m_waveformDrawer(new WaveformDrawer(this))
    , m_udpAnalyzer(new UDPAnalyzer(this))
    , m_serialAnalyzer(new SerialAnalyzer(this))
    , m_tableView(nullptr)
    , m_tableModel(nullptr)
{
    ui->setupUi(this);

    // 🔴 修复：创建工具栏
    QToolBar *mainToolBar = addToolBar("主工具栏");
    mainToolBar->setObjectName("mainToolBar");

    // 添加数据库查看按钮
    QAction *viewDBAction = mainToolBar->addAction("📊 查看数据库");
    connect(viewDBAction, &QAction::triggered, this, &MainWindow::onViewDatabaseButton_clicked);

    setupUI();
    setupConnections();
    setupDatabaseView();

    // 设置标签页样式
    m_tabWidget->setTabPosition(QTabWidget::West);
    m_tabWidget->setStyleSheet(
        "QTabWidget::pane { border: 1px solid #C4C4C3; }"
        "QTabBar::tab { background: #F0F0F0; padding: 8px 12px; }"
        "QTabBar::tab:selected { background: white; border-left: 3px solid #0078D7; }"
        );
}

void MainWindow::setupUI()
{
    // 设置中心部件为标签页
    setCentralWidget(m_tabWidget);

    // 添加功能标签页
    m_tabWidget->addTab(m_waveformDrawer, "波形绘制");
    m_tabWidget->addTab(m_udpAnalyzer, "模拟信号(UDP)");
    m_tabWidget->addTab(m_serialAnalyzer, "数字信号(UART)");

    // 设置窗口属性
    setWindowTitle("信号分析工具 v1.0.0");
    resize(1400, 900);
    setMinimumSize(1000, 700);

    // 设置状态栏
    statusBar()->showMessage("就绪 - 欢迎使用信号分析工具");
}

void MainWindow::setupConnections()
{
    // 标签页切换信号
    connect(m_tabWidget, &QTabWidget::currentChanged, this, &MainWindow::onTabChanged);

    // 连接功能模块信号
    connect(m_waveformDrawer, &WaveformDrawer::dataGenerated, this, &MainWindow::onWaveformDataGenerated);
    connect(m_udpAnalyzer, &UDPAnalyzer::dataReceived, this, &MainWindow::onUDPSignalReceived);
    connect(m_serialAnalyzer, &SerialAnalyzer::dataReceived, this, &MainWindow::onSerialDataReceived);
}

// 🔴 添加缺失的槽函数实现
void MainWindow::onTabChanged(int index)
{
    QString tabName = m_tabWidget->tabText(index);
    statusBar()->showMessage(QString("切换到: %1").arg(tabName), 2000);
}

void MainWindow::onWaveformDataGenerated(const QVector<int>& data, int bitWidth)
{
    statusBar()->showMessage(
        QString("波形数据生成: %1个点, 位宽: %2位").arg(data.size()).arg(bitWidth), 3000);
}

void MainWindow::onUDPSignalReceived(const QByteArray& data)
{
    statusBar()->showMessage(
        QString("UDP数据接收: %1字节").arg(data.size()), 3000);
}

void MainWindow::onSerialDataReceived(const QByteArray& data)
{
    statusBar()->showMessage(
        QString("串口数据接收: %1字节").arg(data.size()), 3000);
}

MainWindow::~MainWindow()
{
    delete ui;
    delete m_tableView;
    delete m_tableModel;
}
void MainWindow::setupDatabaseView()
{
    // 这里只初始化指针，实际创建在 onViewDatabaseButton_clicked
    m_tableView = nullptr;
    m_tableModel = nullptr;
}

void MainWindow::onViewDatabaseButton_clicked()
{

    if (!m_tableView) {
        createDatabaseView();
    }

    if (m_tableView->isHidden()) {
        m_tableView->show();
        refreshTableView();
    } else {
        m_tableView->hide();
    }
}

void MainWindow::createDatabaseView()
{
    // 🔴 修改：实际创建表格视图
    m_tableView = new QTableView(this);
    m_tableView->setGeometry(50, 50, 700, 400);
    m_tableView->setWindowTitle("数据库查看器");
    m_tableView->setWindowFlags(Qt::Window);

    // 创建数据模型
    m_tableModel = new QSqlTableModel(this);
    m_tableModel->setTable("waveform_records");

    // 设置列显示名称
    m_tableModel->setHeaderData(0, Qt::Horizontal, tr("ID"));
    m_tableModel->setHeaderData(1, Qt::Horizontal, tr("名称"));
    m_tableModel->setHeaderData(2, Qt::Horizontal, tr("描述"));
    m_tableModel->setHeaderData(4, Qt::Horizontal, tr("点数"));
    m_tableModel->setHeaderData(5, Qt::Horizontal, tr("位宽"));
    m_tableModel->setHeaderData(9, Qt::Horizontal, tr("创建时间"));

    // 设置表格属性
    m_tableView->setModel(m_tableModel);
    m_tableView->setAlternatingRowColors(true);
    m_tableView->resizeColumnsToContents();

    // 设置选择行为
    m_tableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_tableView->setSelectionMode(QAbstractItemView::SingleSelection);

    // 初始隐藏
    m_tableView->hide();
}

void MainWindow::refreshTableView()
{
    if (!m_tableModel || !m_tableView) {
        return;
    }

    if (!m_tableModel->select()) {
        QMessageBox::critical(this, "错误",
                              "无法加载数据:\n" + m_tableModel->lastError().text());
        return;
    }

    int rowCount = m_tableModel->rowCount();
    qDebug() << "表格行数:" << rowCount;

    // 显示数据预览
    for (int i = 0; i < qMin(rowCount, 5); ++i) {  // 显示前5行
        QSqlRecord record = m_tableModel->record(i);
        QString name = record.value("name").toString();
        int points = record.value("point_count").toInt();
        qDebug() << "行" << i << ":" << name << "点数:" << points;
    }

    // 自动调整列宽
    m_tableView->resizeColumnsToContents();
}
