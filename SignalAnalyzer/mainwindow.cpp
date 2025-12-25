#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "waveformdrawer.h"
#include "udpanalyzer.h"
#include "serialanalyzer.h"
#include "databaseviewer.h"
#include "dbmanager.h"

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
#include <QFile>
void generateBatchWaveforms(int count = 10);

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , m_tabWidget(new QTabWidget(this))
    , m_waveformDrawer(new WaveformDrawer(this))
    , m_udpAnalyzer(new UDPAnalyzer(this))
    , m_serialAnalyzer(new SerialAnalyzer(this))
    , m_databaseViewer(new DatabaseViewer(this))  // 初始化数据库查看器
    , m_tableView(nullptr)
    , m_tableModel(nullptr)
    , m_mainToolBar(nullptr)
    , m_statusBar(nullptr)
{
    ui->setupUi(this);

    // 创建主工具栏
    QToolBar* mainToolBar = addToolBar("主工具栏");
    mainToolBar->setObjectName("mainToolBar");

    // 添加数据库查看按钮
    QAction* viewDBAction = mainToolBar->addAction("查看数据库");
    connect(viewDBAction, &QAction::triggered, this, &MainWindow::onViewDatabaseButtonClicked);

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
    m_tabWidget->addTab(m_databaseViewer, "数据库管理");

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

    // 连接波形保存信号到数据库刷新
    connect(m_waveformDrawer, &WaveformDrawer::waveformSaved, m_databaseViewer, &DatabaseViewer::refresh);
}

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
    statusBar()->showMessage(QString("UDP数据接收: %1字节").arg(data.size()), 3000);
}

void MainWindow::onSerialDataReceived(const QByteArray& data)
{
    statusBar()->showMessage(QString("串口数据接收: %1字节").arg(data.size()), 3000);
}

void MainWindow::setupDatabaseView()
{
    // 延迟创建数据库视图
    m_tableView = nullptr;
    m_tableModel = nullptr;
}

void MainWindow::onViewDatabaseButtonClicked()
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
    m_tableView = new QTableView(this);
    m_tableView->setGeometry(50, 50, 800, 500);
    m_tableView->setWindowTitle("波形记录数据库");
    m_tableView->setWindowFlags(Qt::Window);

    // 创建数据模型
    m_tableModel = new QSqlTableModel(this);
    m_tableModel->setTable("waveform_records");

    // 设置编辑策略为手动提交[7](@ref)
    m_tableModel->setEditStrategy(QSqlTableModel::OnManualSubmit);

    // 设置表头标签
    m_tableModel->setHeaderData(m_tableModel->fieldIndex("id"), Qt::Horizontal, "ID");
    m_tableModel->setHeaderData(m_tableModel->fieldIndex("name"), Qt::Horizontal, "名称");
    m_tableModel->setHeaderData(m_tableModel->fieldIndex("description"), Qt::Horizontal, "描述");
    m_tableModel->setHeaderData(m_tableModel->fieldIndex("point_count"), Qt::Horizontal, "点数");
    m_tableModel->setHeaderData(m_tableModel->fieldIndex("bit_width"), Qt::Horizontal, "位宽");
    m_tableModel->setHeaderData(m_tableModel->fieldIndex("created_at"), Qt::Horizontal, "创建时间");

    // 设置排序
    m_tableModel->setSort(m_tableModel->fieldIndex("id"), Qt::DescendingOrder);

    m_tableView->setModel(m_tableModel);
    m_tableView->setAlternatingRowColors(true);
    m_tableView->setSelectionMode(QAbstractItemView::SingleSelection);
    m_tableView->setSelectionBehavior(QAbstractItemView::SelectRows);

    // 添加数据库操作按钮
    addDatabaseActions();

    m_tableView->hide();
}

void MainWindow::refreshTableView()
{
    if (!m_tableModel || !m_tableView) {
        qDebug() << "模型或视图未初始化";
        return;
    }

    // 确保数据库连接正常[8](@ref)
    if (!m_tableModel->database().isOpen()) {
        QMessageBox::critical(this, "数据库错误", "数据库连接已断开");
        return;
    }

    if (!m_tableModel->select()) {
        QString error = m_tableModel->lastError().text();
        QMessageBox::critical(this, "查询错误", "无法加载数据:\n" + error);
        return;
    }

    int rowCount = m_tableModel->rowCount();
    statusBar()->showMessage(QString("共加载 %1 条记录").arg(rowCount));

    qDebug() << "数据库记录加载完成，共" << rowCount << "条记录";
    m_tableView->resizeColumnsToContents();
}

void MainWindow::addDatabaseActions()
{
    QToolBar* dbToolBar = addToolBar("数据库操作");

    QAction* addAction = dbToolBar->addAction("添加记录");
    QAction* deleteAction = dbToolBar->addAction("删除记录");
    QAction* refreshAction = dbToolBar->addAction("刷新");
    QAction* saveAction = dbToolBar->addAction("保存更改");

    connect(addAction, &QAction::triggered, this, &MainWindow::onAddRecord);
    connect(deleteAction, &QAction::triggered, this, &MainWindow::onDeleteRecord);
    connect(refreshAction, &QAction::triggered, this, &MainWindow::onRefreshTable);
    connect(saveAction, &QAction::triggered, this, &MainWindow::onSaveChanges);
}

void MainWindow::onAddRecord()
{
    if (!m_tableModel) return;

    int row = m_tableModel->rowCount();
    if (m_tableModel->insertRow(row)) {
        // 设置默认值
        QModelIndex index = m_tableModel->index(row, m_tableModel->fieldIndex("name"));
        m_tableModel->setData(index, "新波形_" + QDateTime::currentDateTime().toString("yyyyMMdd_hhmmss"));

        qDebug() << "新记录已添加，请填写详细信息";
    }
}

void MainWindow::onDeleteRecord()
{
    if (!m_tableModel || !m_tableView) return;

    QModelIndexList selected = m_tableView->selectionModel()->selectedRows();
    if (selected.isEmpty()) {
        QMessageBox::information(this, "提示", "请先选择要删除的记录");
        return;
    }

    int row = selected.first().row();
    QString name = m_tableModel->data(m_tableModel->index(row, m_tableModel->fieldIndex("name"))).toString();

    int result = QMessageBox::question(this, "确认删除",
                                       QString("确定要删除波形 '%1' 吗？").arg(name),
                                       QMessageBox::Yes | QMessageBox::No);

    if (result == QMessageBox::Yes) {
        m_tableModel->removeRow(row);

        // 立即提交删除操作
        if (m_tableModel->submitAll()) {
            QMessageBox::information(this, "成功", "记录已删除");
            refreshTableView();
        } else {
            QMessageBox::critical(this, "错误", "删除失败:\n" + m_tableModel->lastError().text());
            m_tableModel->revertAll();
        }
    }
}

void MainWindow::onRefreshTable()
{
    refreshTableView();
}

void MainWindow::onSaveChanges()
{
    if (!m_tableModel) return;

    // 开始事务处理[7](@ref)
    m_tableModel->database().transaction();
    if (m_tableModel->submitAll()) {
        m_tableModel->database().commit();
        statusBar()->showMessage("更改已保存到数据库", 3000);
    } else {
        m_tableModel->database().rollback();
        QMessageBox::critical(this, "错误", "保存失败: " + m_tableModel->lastError().text());
    }
}

void MainWindow::generateTestWaveforms()
{
    qDebug() << "开始生成测试波形数据...";

    // 方案1：将函数声明为全局函数
    // 在mainwindow.cpp顶部添加声明
    // extern void generateBatchWaveforms(int count);

    ::generateBatchWaveforms(20);  // 添加全局作用域限定符::

    QMessageBox::information(this, "完成", "测试波形数据生成完成！");
}


MainWindow::~MainWindow()
{
    delete ui;
    delete m_tableView;
    delete m_tableModel;
}
