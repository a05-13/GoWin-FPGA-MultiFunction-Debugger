// databaseviewer.cpp
#include "databaseviewer.h"
#include "dbmanager.h"
#include "waveformpreviewtooltip.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QTableView>
#include <QLineEdit>
#include <QPushButton>
#include <QHeaderView>
#include <QMessageBox>
#include <QDebug>
#include <QInputDialog>
#include <QMouseEvent>
#include <QTimer>
#include <QDateTime>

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
    , m_previewTooltip(nullptr)
    , m_hoverTimer(nullptr)
    , m_lastHoveredRecordId(-1)
{
    setupUI();
    setupConnections();
    refresh();
    setupHoverPreview();
}

DatabaseViewer::~DatabaseViewer()
{
    delete m_previewTooltip;
    delete m_hoverTimer;
}

void DatabaseViewer::setupUI()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);

    // 顶部工具栏
    QHBoxLayout *toolbarLayout = new QHBoxLayout();
    m_searchEdit->setPlaceholderText("搜索波形...");

    toolbarLayout->addWidget(m_searchEdit);
    toolbarLayout->addWidget(m_refreshBtn);
    toolbarLayout->addWidget(m_addBtn);
    toolbarLayout->addWidget(m_editBtn);
    toolbarLayout->addWidget(m_deleteBtn);
    toolbarLayout->addWidget(m_saveBtn);
    toolbarLayout->addWidget(m_revertBtn);
    toolbarLayout->addStretch();

    // 表格视图
    m_tableView->setModel(m_model);
    m_tableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_tableView->setSelectionMode(QAbstractItemView::SingleSelection);
    m_tableView->horizontalHeader()->setStretchLastSection(true);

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
// databaseviewer.cpp
void DatabaseViewer::onTableHover(const QPoint& pos)
{
    if (!m_tableView) {
        return;  // 表格视图未初始化
    }

    // 获取鼠标位置对应的模型索引
    QModelIndex index = m_tableView->indexAt(pos);

    if (index.isValid()) {
        // 获取记录ID（假设ID在第一列）
        QModelIndex idIndex = index.model()->index(index.row(), 0);
        int recordId = index.model()->data(idIndex).toInt();

        // 如果上次悬停的不是同一条记录
        if (recordId != m_lastHoveredRecordId) {
            m_lastHoveredRecordId = recordId;

            // 启动定时器，延迟显示预览
            if (m_hoverTimer) {
                m_hoverTimer->start(300);  // 300ms延迟
            }

            qDebug() << "悬停在记录ID:" << recordId;
        }
    } else {
        // 鼠标不在有效行上，停止定时器并隐藏预览
        if (m_hoverTimer) {
            m_hoverTimer->stop();
        }

        if (m_previewTooltip && m_previewTooltip->isVisible()) {
            m_previewTooltip->hide();
        }

        m_lastHoveredRecordId = -1;
    }
}
//读取数据库->界面
void DatabaseViewer::refresh()
{
    m_model->setTable("waveform_records");
    m_model->setEditStrategy(QSqlTableModel::OnManualSubmit);

    // 设置列头显示名称
    m_model->setHeaderData(m_model->fieldIndex("id"), Qt::Horizontal, "ID");
    m_model->setHeaderData(m_model->fieldIndex("name"), Qt::Horizontal, "波形名称");
    m_model->setHeaderData(m_model->fieldIndex("curve_mode"), Qt::Horizontal, "模式");
    m_model->setHeaderData(m_model->fieldIndex("bit_width"), Qt::Horizontal, "位宽");
    m_model->setHeaderData(m_model->fieldIndex("point_count"), Qt::Horizontal, "点数");
    m_model->setHeaderData(m_model->fieldIndex("description"), Qt::Horizontal, "描述");
    m_model->setHeaderData(m_model->fieldIndex("file_path"), Qt::Horizontal, "文件路径");
    m_model->setHeaderData(m_model->fieldIndex("file_hash"), Qt::Horizontal, "哈希值");
    m_model->setHeaderData(m_model->fieldIndex("control_points"), Qt::Horizontal, "控制点");
    m_model->setHeaderData(m_model->fieldIndex("created_at"), Qt::Horizontal, "创建时间");

    m_model->setSort(m_model->fieldIndex("id"), Qt::DescendingOrder);

    if (!m_model->select()) {
        QMessageBox::critical(this, "错误", "无法加载数据库记录:\n" + m_model->lastError().text());
        return;
    }

    // 按新顺序设置列显示
    m_tableView->setColumnHidden(m_model->fieldIndex("file_hash"), true);  // 隐藏哈希列
    m_tableView->setColumnHidden(m_model->fieldIndex("control_points"), true);  // 隐藏控制点列

    // 调整列宽
    m_tableView->resizeColumnsToContents();

    // 特别设置某些列的宽度
    m_tableView->setColumnWidth(m_model->fieldIndex("name"), 150);
    m_tableView->setColumnWidth(m_model->fieldIndex("description"), 200);
    m_tableView->setColumnWidth(m_model->fieldIndex("file_path"), 300);
    m_tableView->setColumnWidth(m_model->fieldIndex("curve_mode"), 60);
    m_tableView->setColumnWidth(m_model->fieldIndex("bit_width"), 50);
    m_tableView->setColumnWidth(m_model->fieldIndex("point_count"), 60);

    int rowCount = m_model->rowCount();
    qDebug() << "数据库记录加载完成，共" << rowCount << "条记录";

}

void DatabaseViewer::onSaveSuccess()
{
    refresh();
    QMessageBox::information(this, "刷新", "数据库已刷新");
}

void DatabaseViewer::onAddClicked()
{
    QString name = QInputDialog::getText(this, "添加新波形", "请输入波形名称:",
                                         QLineEdit::Normal,
                                         QString("新波形_%1").arg(QDateTime::currentDateTime().toString("yyyyMMdd_hhmmss")));

    if (name.isEmpty()) {
        return;
    }

    int row = m_model->rowCount();
    m_model->insertRow(row);

    m_model->setData(m_model->index(row, m_model->fieldIndex("name")), name);
    m_model->setData(m_model->index(row, m_model->fieldIndex("created_at")), QDateTime::currentDateTime().toString(Qt::ISODate));
    m_model->setData(m_model->index(row, m_model->fieldIndex("point_count")), 0);
    m_model->setData(m_model->index(row, m_model->fieldIndex("bit_width")), 16);
    m_model->setData(m_model->index(row, m_model->fieldIndex("curve_mode")), "smooth");

    m_tableView->scrollToBottom();
    m_tableView->selectRow(row);

    QMessageBox::information(this, "提示", "已添加新记录，请填写详细信息后点击保存按钮");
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

    m_tableView->edit(selected.first());
}

void DatabaseViewer::onSearchTextChanged(const QString& text)
{
    if (text.isEmpty()) {
        m_model->setFilter("");
    } else {
        QString filter = QString("name LIKE '%%1%' OR description LIKE '%%1%'").arg(text);
        m_model->setFilter(filter);
    }

    m_model->select();
    m_tableView->resizeColumnsToContents();
}

void DatabaseViewer::onRowDoubleClicked(const QModelIndex &index)
{
    showRecordDetails(index.row());
}

void DatabaseViewer::onSaveChanges()
{
    m_model->database().transaction();

    if (m_model->submitAll()) {
        m_model->database().commit();
        QMessageBox::information(this, "成功", "所有更改已保存到数据库");
    } else {
        m_model->database().rollback();
        QMessageBox::critical(this, "错误", "保存失败:\n" + m_model->lastError().text());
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

    QString details = "波形详情:\n\n";
    QStringList fields = {"id", "name", "description", "point_count", "bit_width", "curve_mode", "created_at"};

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

void DatabaseViewer::setupHoverPreview()
{
    m_previewTooltip = new WaveformPreviewTooltip(this);

    m_hoverTimer = new QTimer(this);
    m_hoverTimer->setSingleShot(true);
    m_hoverTimer->setInterval(300);

    connect(m_hoverTimer, &QTimer::timeout, this, [this]() {
        if (m_lastHoveredRecordId != -1 && m_previewTooltip) {
            QPoint globalPos = QCursor::pos();
            m_previewTooltip->showTooltip(globalPos, m_lastHoveredRecordId);
        }
    });

    m_tableView->setMouseTracking(true);
    m_tableView->viewport()->installEventFilter(this);
}

bool DatabaseViewer::eventFilter(QObject *obj, QEvent *event)
{
    if (obj == m_tableView->viewport()) {
        QMouseEvent *mouseEvent = static_cast<QMouseEvent*>(event);

        switch (event->type()) {
        case QEvent::MouseMove: {
            QModelIndex index = m_tableView->indexAt(mouseEvent->pos());
            if (index.isValid()) {
                QModelIndex idIndex = index.model()->index(index.row(), 0);
                int recordId = index.model()->data(idIndex).toInt();

                if (recordId != m_lastHoveredRecordId) {
                    m_lastHoveredRecordId = recordId;
                    m_hoverTimer->start();
                }
            } else {
                m_hoverTimer->stop();
                if (m_previewTooltip) {
                    m_previewTooltip->hideTooltip();
                }
                m_lastHoveredRecordId = -1;
            }
            break;
        }
        case QEvent::Leave: {
            m_hoverTimer->stop();
            if (m_previewTooltip) {
                m_previewTooltip->hideTooltip();
            }
            m_lastHoveredRecordId = -1;
            break;
        }
        default:
            break;
        }
    }

    return QWidget::eventFilter(obj, event);
}

void DatabaseViewer::hidePreviewTooltip()
{
    if (m_previewTooltip) {
        m_previewTooltip->hideTooltip();
    }
}
