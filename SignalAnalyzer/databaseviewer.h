// databaseviewer.h
#ifndef DATABASEVIEWER_H
#define DATABASEVIEWER_H

#include <QWidget>
#include <QSqlTableModel>
#include "waveformpreviewtooltip.h"

QT_BEGIN_NAMESPACE
class QTableView;
class QLineEdit;
class QSqlTableModel;
class QVBoxLayout;
class QHBoxLayout;
class QPushButton;

QT_END_NAMESPACE
namespace Ui {
class DatabaseViewer;  // 前向声明
}

class DatabaseViewer : public QWidget
{
    Q_OBJECT

public:
    explicit DatabaseViewer(QWidget *parent = nullptr);
    ~DatabaseViewer();


protected:
    bool eventFilter(QObject *obj, QEvent *event) override;  // 添加override

public slots:
    void refresh();  // 刷新表格数据
    void onSaveSuccess();  // 保存成功时调用


private slots:
    void onAddClicked();
    void onDeleteClicked();
    void onEditClicked();
    void onSearchTextChanged(const QString& text);
    void onRowDoubleClicked(const QModelIndex &index);
    void onSaveChanges();
    void onRevertChanges();
    void onTableHover(const QPoint& pos); // 鼠标悬停处理函数
    void hidePreviewTooltip();           // 隐藏预览工具提示

private:
    Ui::DatabaseViewer *ui;
    void setupUI();
    void setupConnections();
    void showRecordDetails(int row);
    void setupHoverPreview();                 // 初始化悬停预览功能

private:
    QSqlTableModel *m_model;
    QTableView *m_tableView;

    // UI 组件
    QLineEdit *m_searchEdit;
    QPushButton *m_refreshBtn;
    QPushButton *m_addBtn;
    QPushButton *m_deleteBtn;
    QPushButton *m_editBtn;
    QPushButton *m_saveBtn;
    QPushButton *m_revertBtn;
    QVBoxLayout *m_mainLayout;

    WaveformPreviewTooltip *m_previewTooltip; // 预览工具提示
    QTimer *m_hoverTimer;                     // 悬停延迟定时器
    int m_lastHoveredRecordId;               // 最后悬停的记录ID

};
#endif // DATABASEVIEWER_H
