#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "waveformdrawer.h"
#include "udpanalyzer.h"
#include "serialanalyzer.h"

#include <QTabWidget>
#include <QStatusBar>
#include <QLabel>
#include <QMessageBox>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , m_tabWidget(new QTabWidget(this))
    , m_waveformDrawer(new WaveformDrawer(this))
    , m_udpAnalyzer(new UDPAnalyzer(this))
    , m_serialAnalyzer(new SerialAnalyzer(this))
{
    ui->setupUi(this);
    setupUI();
    setupConnections();

    // 设置标签页样式
    m_tabWidget->setTabPosition(QTabWidget::West);  // 标签在左侧垂直排列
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
}
