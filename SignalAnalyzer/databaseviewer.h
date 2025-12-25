// databaseviewer.h
#ifndef DATABASEVIEWER_H
#define DATABASEVIEWER_H

#include <QWidget>
#include <QSqlTableModel>

QT_BEGIN_NAMESPACE
class QTableView;
class QLineEdit;
class QPushButton;
QT_END_NAMESPACE

class DatabaseViewer : public QWidget
{
    Q_OBJECT

public:
    explicit DatabaseViewer(QWidget *parent = nullptr);
    ~DatabaseViewer();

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

private:
    void setupUI();
    void setupConnections();
    void showRecordDetails(int row);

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
};
#endif // DATABASEVIEWER_H
