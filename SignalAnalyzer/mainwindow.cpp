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
#include <QFile>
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
    m_tableView = new QTableView(this);
    m_tableView->setGeometry(50, 50, 800, 500);
    m_tableView->setWindowTitle("波形记录数据库");
    m_tableView->setWindowFlags(Qt::Window);

    // 创建数据模型
    m_tableModel = new QSqlTableModel(this);
    m_tableModel->setTable("waveform_records");

    // 设置编辑策略为手动提交[6](@ref)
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

    // 添加删除按钮到工具栏
    addDatabaseActions();

    m_tableView->hide();
}

void MainWindow::refreshTableView()
{
    if (!m_tableModel || !m_tableView) {
        qDebug() << "模型或视图未初始化";
        return;
    }

    // 确保数据库连接正常[5](@ref)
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

    qDebug() << "=== 数据库记录预览 ===";
    for (int i = 0; i < qMin(rowCount, 3); ++i) {
        // 使用索引方式安全获取数据
        int nameCol = m_tableModel->fieldIndex("name");
        int pointsCol = m_tableModel->fieldIndex("point_count");
        int timeCol = m_tableModel->fieldIndex("created_at");

        QString name = m_tableModel->data(m_tableModel->index(i, nameCol)).toString();
        QString points = m_tableModel->data(m_tableModel->index(i, pointsCol)).toString();
        QString time = m_tableModel->data(m_tableModel->index(i, timeCol)).toString();

        qDebug() << "记录" << i << ":" << name << "点数:" << points << "时间:" << time;
    }
    qDebug() << "=====================";

    m_tableView->resizeColumnsToContents();
}


void MainWindow::addDatabaseActions()
{
    QToolBar *dbToolBar = addToolBar("数据库操作");

    QAction *addAction = dbToolBar->addAction("➕ 添加记录");
    QAction *deleteAction = dbToolBar->addAction("🗑️ 删除记录");
    QAction *refreshAction = dbToolBar->addAction("🔄 刷新");
    QAction *saveAction = dbToolBar->addAction("💾 保存更改");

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

    int result = QMessageBox::question(this, "确认删除",
                                       "确定要删除选中的记录吗？",
                                       QMessageBox::Yes | QMessageBox::No);

    if (result == QMessageBox::Yes) {
        foreach (QModelIndex index, selected) {
            m_tableModel->removeRow(index.row());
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
        QMessageBox::critical(this, "错误",
                              "保存失败: " + m_tableModel->lastError().text());
    }
}
bool WaveformDrawer::saveWaveformToFile(const QString& filePath, const QVector<int>& data)
{
    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        qWarning() << "无法打开文件:" << filePath << "错误:" << file.errorString();
        return false;
    }

    QTextStream out(&file);
    out.setEncoding(QStringConverter::Utf8);

    // 写入文件头信息
    out << "# 波形数据文件\n";
    out << "# 生成时间: " << QDateTime::currentDateTime().toString() << "\n";
    out << "# 数据点数: " << data.size() << "\n";
    out << "# 数据格式: 十进制整数\n";
    out << "=====================\n";

    // 写入数据
    for (int i = 0; i < data.size(); ++i) {
        out << data[i];
        if (i < data.size() - 1) {
            out << ",";
        }

        // 每10个数据换行
        if ((i + 1) % 10 == 0) {
            out << "\n";
        }
    }

    file.close();
    return true;
}
