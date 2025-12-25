// databaseviewer.cpp
#include "databaseviewer.h"
#include "dbmanager.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QTableView>
#include <QLineEdit>
#include <QPushButton>
#include <QHeaderView>
#include <QMessageBox>
#include <QDebug>
#include <QInputDialog>

DatabaseViewer::DatabaseViewer(QWidget *parent)
    : QWidget(parent)
    , m_model(new QSqlTableModel(this))
    , m_tableView(new QTableView(this))
    , m_searchEdit(new QLineEdit(this))
    , m_refreshBtn(new QPushButton("🔄 刷新", this))
    , m_addBtn(new QPushButton("➕ 添加", this))
    , m_deleteBtn(new QPushButton("🗑️ 删除", this))
    , m_editBtn(new QPushButton("✏️ 编辑", this))
    , m_saveBtn(new QPushButton("💾 保存", this))
    , m_revertBtn(new QPushButton("↩️ 撤销", this))
{
    setupUI();
    setupConnections();
    refresh();
}

DatabaseViewer::~DatabaseViewer()
{
    // 自动清理 Qt 对象
}

void DatabaseViewer::setupUI()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);

    // 顶部工具栏
    QHBoxLayout *toolbarLayout = new QHBoxLayout();
    m_searchEdit->setPlaceholderText("搜索波形名称或描述...");
    m_searchEdit->setClearButtonEnabled(true);
    m_searchEdit->setFixedWidth(200);

    toolbarLayout->addWidget(m_searchEdit);
    toolbarLayout->addWidget(m_refreshBtn);
    toolbarLayout->addWidget(m_addBtn);
    toolbarLayout->addWidget(m_editBtn);
    toolbarLayout->addWidget(m_deleteBtn);
    toolbarLayout->addWidget(m_saveBtn);
    toolbarLayout->addWidget(m_revertBtn);
    toolbarLayout->addStretch();

    // 表格设置
    m_tableView->setModel(m_model);
    m_tableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_tableView->setSelectionMode(QAbstractItemView::SingleSelection);
    m_tableView->setAlternatingRowColors(true);
    m_tableView->setSortingEnabled(true);

    // 设置列宽策略
    m_tableView->horizontalHeader()->setStretchLastSection(true);
    m_tableView->setContextMenuPolicy(Qt::CustomContextMenu);

    mainLayout->addLayout(toolbarLayout);
    mainLayout->addWidget(m_tableView);

    setLayout(mainLayout);
}

void DatabaseViewer::setupConnections()
{
    connect(m_refreshBtn, &QPushButton::clicked, this, &DatabaseViewer::refresh);
    connect(m_addBtn, &QPushButton::clicked, this, &DatabaseViewer::onAddClicked);
    connect(m_deleteBtn, &QPushButton::clicked, this, &DatabaseViewer::onDeleteClicked);
    connect(m_editBtn, &QPushButton::clicked, this, &DatabaseViewer::onEditClicked);
    connect(m_saveBtn, &QPushButton::clicked, this, &DatabaseViewer::onSaveChanges);
    connect(m_revertBtn, &QPushButton::clicked, this, &DatabaseViewer::onRevertChanges);
    connect(m_searchEdit, &QLineEdit::textChanged, this, &DatabaseViewer::onSearchTextChanged);
    connect(m_tableView, &QTableView::doubleClicked, this, &DatabaseViewer::onRowDoubleClicked);
}

void DatabaseViewer::refresh()
{
    // 设置模型
    m_model->setTable("waveform_records");
    m_model->setEditStrategy(QSqlTableModel::OnManualSubmit);

    // 设置列头显示名称
    m_model->setHeaderData(m_model->fieldIndex("id"), Qt::Horizontal, "ID");
    m_model->setHeaderData(m_model->fieldIndex("name"), Qt::Horizontal, "波形名称");
    m_model->setHeaderData(m_model->fieldIndex("description"), Qt::Horizontal, "描述");
    m_model->setHeaderData(m_model->fieldIndex("point_count"), Qt::Horizontal, "点数");
    m_model->setHeaderData(m_model->fieldIndex("bit_width"), Qt::Horizontal, "位宽");
    m_model->setHeaderData(m_model->fieldIndex("curve_mode"), Qt::Horizontal, "曲线模式");
    m_model->setHeaderData(m_model->fieldIndex("created_at"), Qt::Horizontal, "创建时间");

    // 默认按ID降序排列
    m_model->setSort(m_model->fieldIndex("id"), Qt::DescendingOrder);

    // 执行查询
    if (!m_model->select()) {
        QMessageBox::critical(this, "错误", "无法加载数据库记录:\n" + m_model->lastError().text());
        return;
    }

    // 自动调整列宽
    m_tableView->resizeColumnsToContents();

    int rowCount = m_model->rowCount();
    qDebug() << "数据库记录加载完成，共" << rowCount << "条记录";
}

void DatabaseViewer::onSaveSuccess()
{
    // 当波形保存成功时调用
    refresh();
    QMessageBox::information(this, "刷新", "数据库已刷新");
}

void DatabaseViewer::onAddClicked()
{
    // 获取新波形名称
    QString name = QInputDialog::getText(this, "添加新波形", "请输入波形名称:",
                                         QLineEdit::Normal,
                                         QString("新波形_%1").arg(QDateTime::currentDateTime().toString("yyyyMMdd_hhmmss")));

    if (name.isEmpty()) {
        return; // 用户取消
    }

    // 插入新行
    int row = m_model->rowCount();
    m_model->insertRow(row);

    // 设置默认值
    QModelIndex nameIndex = m_model->index(row, m_model->fieldIndex("name"));
    m_model->setData(nameIndex, name);

    QModelIndex timeIndex = m_model->index(row, m_model->fieldIndex("created_at"));
    m_model->setData(timeIndex, QDateTime::currentDateTime().toString(Qt::ISODate));

    QModelIndex pointsIndex = m_model->index(row, m_model->fieldIndex("point_count"));
    m_model->setData(pointsIndex, 0);

    QModelIndex widthIndex = m_model->index(row, m_model->fieldIndex("bit_width"));
    m_model->setData(widthIndex, 16);

    QModelIndex modeIndex = m_model->index(row, m_model->fieldIndex("curve_mode"));
    m_model->setData(modeIndex, "smooth");

    // 滚动到新行
    m_tableView->scrollToBottom();
    m_tableView->selectRow(row);

    QMessageBox::information(this, "提示",
                             "已添加新记录，请填写详细信息后点击保存按钮");
}

void DatabaseViewer::onDeleteClicked()
{
    QModelIndexList selected = m_tableView->selectionModel()->selectedRows();
    if (selected.isEmpty()) {
        QMessageBox::information(this, "提示", "请先选择要删除的记录");
        return;
    }

    int row = selected.first().row();
    QString name = m_model->data(m_model->index(row, m_model->fieldIndex("name"))).toString();
    int id = m_model->data(m_model->index(row, m_model->fieldIndex("id"))).toInt();

    int reply = QMessageBox::question(this, "确认删除",
                                      QString("确定要删除波形 '%1' (ID: %2) 吗？").arg(name).arg(id),
                                      QMessageBox::Yes | QMessageBox::No);

    if (reply == QMessageBox::Yes) {
        m_model->removeRow(row);

        // 立即提交删除操作
        if (m_model->submitAll()) {
            QMessageBox::information(this, "成功", "记录已删除");
            refresh();
        } else {
            QMessageBox::critical(this, "错误", "删除失败:\n" + m_model->lastError().text());
            m_model->revertAll();
        }
    }
}

void DatabaseViewer::onEditClicked()
{
    QModelIndexList selected = m_tableView->selectionModel()->selectedRows();
    if (selected.isEmpty()) {
        QMessageBox::information(this, "提示", "请先选择要编辑的记录");
        return;
    }

    int row = selected.first().row();
    m_tableView->edit(selected.first());
}

void DatabaseViewer::onSearchTextChanged(const QString& text)
{
    if (text.isEmpty()) {
        m_model->setFilter("");
    } else {
        // 在名称和描述中搜索
        QString filter = QString("name LIKE '%%1%' OR description LIKE '%%1%'").arg(text);
        m_model->setFilter(filter);
    }

    m_model->select();
    m_tableView->resizeColumnsToContents();
}

void DatabaseViewer::onRowDoubleClicked(const QModelIndex &index)
{
    int row = index.row();
    showRecordDetails(row);
}

void DatabaseViewer::onSaveChanges()
{
    // 开始事务
    m_model->database().transaction();

    if (m_model->submitAll()) {
        m_model->database().commit();
        QMessageBox::information(this, "成功", "所有更改已保存到数据库");
    } else {
        m_model->database().rollback();
        QMessageBox::critical(this, "错误",
                              "保存失败:\n" + m_model->lastError().text());
    }
}

void DatabaseViewer::onRevertChanges()
{
    m_model->revertAll();
    QMessageBox::information(this, "撤销", "已撤销所有未保存的更改");
    refresh();
}

void DatabaseViewer::showRecordDetails(int row)
{
    if (row < 0 || row >= m_model->rowCount()) {
        return;
    }

    QString details = QString("波形详情:\n\n");

    // 获取各字段值
    QStringList fields = {"id", "name", "description", "point_count",
                          "bit_width", "curve_mode", "created_at"};

    for (const QString& field : fields) {
        int col = m_model->fieldIndex(field);
        if (col >= 0) {
            QVariant value = m_model->data(m_model->index(row, col));
            QString fieldName = m_model->headerData(col, Qt::Horizontal).toString();
            details += QString("%1: %2\n").arg(fieldName).arg(value.toString());
        }
    }

    QMessageBox::information(this, "记录详情", details);
}
