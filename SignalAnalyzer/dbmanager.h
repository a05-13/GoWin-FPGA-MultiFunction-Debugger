// dbmanager.h
#ifndef DBMANAGER_H
#define DBMANAGER_H

#include <QObject>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QVector>
#include <QJsonObject>

class DBManager : public QObject
{
    Q_OBJECT
public:
    static DBManager* instance();

    bool connectToDatabase(const QString& host, const QString& dbName,
                           const QString& user, const QString& password);

    // 波形记录操作
    int saveWaveformRecord(const QJsonObject& record);
    bool updateWaveformRecord(int id, const QJsonObject& updates);
    bool deleteWaveformRecord(int id, bool softDelete = true);
    QJsonObject getWaveformRecord(int id);
    QVector<QJsonObject> searchWaveformRecords(const QString& keyword,
                                               const QString& tag = "",
                                               int limit = 100, int offset = 0);

    // 统计
    int getTotalCount() const;
    QJsonObject getStatistics() const;

    QString lastError() const { return m_lastError; }

private:
    DBManager(QObject* parent = nullptr);
    ~DBManager();

    static DBManager* m_instance;
    QSqlDatabase m_db;
    QString m_lastError;
    bool initializeTables();
};

#endif // DBMANAGER_H// 初始化数据库连接
