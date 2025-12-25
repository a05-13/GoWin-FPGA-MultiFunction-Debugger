// dbmanager.cpp
#include "dbmanager.h"
#include <QDebug>
#include <QSqlError>
#include <QSqlRecord>
#include <QJsonArray>
#include <QJsonDocument>

// 初始化静态成员变量
DBManager* DBManager::m_instance = nullptr;

DBManager::DBManager(QObject* parent)
    : QObject(parent)
{
    qDebug() << "DBManager created";
}

DBManager::~DBManager()
{
    qDebug() << "DBManager destroyed";

    if (m_db.isOpen()) {
        qDebug() << "Closing database connection";
        m_db.close();
    }
}

DBManager* DBManager::instance()
{
    if (!m_instance) {
        m_instance = new DBManager();
    }
    return m_instance;
}

bool DBManager::connectToDatabase()
{
    m_db = QSqlDatabase::addDatabase("QSQLITE");
    m_db.setDatabaseName("signal_analyzer.db");

    if (!m_db.open()) {
        m_lastError = m_db.lastError().text();
        qCritical() << "数据库连接失败:" << m_lastError;
        return false;
    }

    qInfo() << "✅ SQLite数据库连接成功！";

    if (!initializeTables()) {
        m_lastError = "初始化数据库表失败";
        m_db.close();
        return false;
    }

    return true;
}

bool DBManager::initializeTables()
{
    if (!m_db.isOpen()) {
        m_lastError = "数据库未连接";
        return false;
    }

    QSqlQuery query;

    QString createTable = R"(
        CREATE TABLE IF NOT EXISTS waveform_records (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            name TEXT NOT NULL,                    -- 1. 波形名称
            curve_mode TEXT DEFAULT 'smooth',      -- 2. 平滑/折线
            bit_width INTEGER DEFAULT 16,          -- 3. 位宽
            point_count INTEGER DEFAULT 0,         -- 4. 点数
            description TEXT,                      -- 5. 描述
            file_path TEXT UNIQUE,                 -- 6. 文件路径
            file_hash TEXT,                        -- 7. 文件哈希
            control_points INTEGER DEFAULT 0,      -- 8. 控制点
            created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
            tags TEXT,
            is_favorite BOOLEAN DEFAULT FALSE
        )
    )";

    if (!query.exec(createTable)) {
        m_lastError = query.lastError().text();
        qCritical() << "创建表失败:" << m_lastError;
        return false;
    }

    qInfo() << "✅ 数据库表初始化完成";
    return true;
}

int DBManager::saveWaveformRecord(const QJsonObject& record)
{
    if (!m_db.isOpen()) {
        m_lastError = "数据库未连接";
        return -1;
    }

    if (!record.contains("name")) {
        m_lastError = "缺少必要字段: name";
        return -1;
    }

    if (!record.contains("file_path")) {
        m_lastError = "缺少必要字段: file_path";
        return -1;
    }

    QString name = record.value("name").toString();
    QString filePath = record.value("file_path").toString();

    // 检查文件路径是否已存在
    QSqlQuery checkQuery(m_db);
    checkQuery.prepare("SELECT id FROM waveform_records WHERE file_path = ?");
    checkQuery.addBindValue(filePath);

    if (checkQuery.exec() && checkQuery.next()) {
        int existingId = checkQuery.value(0).toInt();
        qDebug() << "⚠️ 文件已存在，返回现有ID:" << existingId;
        return existingId;
    }

    // 插入新记录
    QSqlQuery query(m_db);
    query.prepare(
        "INSERT INTO waveform_records "
        "(name, description, file_path, file_hash, point_count, bit_width, curve_mode, control_points) "
        "VALUES (?, ?, ?, ?, ?, ?, ?, ?)"
        );

    query.addBindValue(name);
    query.addBindValue(record.value("description").toString(""));
    query.addBindValue(filePath);
    query.addBindValue(record.value("file_hash").toString(""));
    query.addBindValue(record.value("point_count").toInt(0));
    query.addBindValue(record.value("bit_width").toInt(16));
    query.addBindValue(record.value("curve_mode").toString("smooth"));
    query.addBindValue(record.value("control_points").toInt(0));

    if (!query.exec()) {
        m_lastError = query.lastError().text();
        qWarning() << "保存波形记录失败:" << m_lastError;
        return -1;
    }

    int id = query.lastInsertId().toInt();
    qDebug() << "✅ 保存波形记录成功，ID:" << id;
    return id;
}

QJsonObject DBManager::getWaveformRecordById(int recordId)
{
    QJsonObject record;

    if (!m_db.isOpen() || recordId <= 0) {
        m_lastError = "参数无效或数据库未连接";
        return record;
    }

    QSqlQuery query(m_db);
    query.prepare("SELECT id, name, description, file_path, point_count, bit_width, curve_mode, created_at "
                  "FROM waveform_records WHERE id = ?");
    query.addBindValue(recordId);

    if (query.exec() && query.next()) {
        QSqlRecord sqlRecord = query.record();
        for (int i = 0; i < sqlRecord.count(); ++i) {
            QString fieldName = sqlRecord.fieldName(i);
            QVariant value = query.value(i);

            // 🔴 修复：使用正确的Qt6类型检查方式
            switch (value.metaType().id()) {
            case QMetaType::QString:
                record[fieldName] = value.toString();
                break;
            case QMetaType::Int:
                record[fieldName] = value.toInt();
                break;
            case QMetaType::Double:
                record[fieldName] = value.toDouble();
                break;
            case QMetaType::Bool:
                record[fieldName] = value.toBool();
                break;
            default:
                record[fieldName] = value.toString();
                break;
            }
        }
    } else {
        qDebug() << "未找到记录ID:" << recordId << "错误:" << query.lastError().text();
    }

    return record;
}

QVector<QJsonObject> DBManager::searchWaveformRecords(const QString& keyword, const QString& tag, int limit, int offset)
{
    QVector<QJsonObject> results;

    if (!m_db.isOpen()) {
        m_lastError = "数据库未连接";
        return results;
    }

    QString queryStr = "SELECT * FROM waveform_records WHERE 1=1";
    QVariantList params;

    if (!keyword.isEmpty()) {
        queryStr += " AND (name LIKE ? OR description LIKE ?)";
        params << "%" + keyword + "%" << "%" + keyword + "%";
    }

    queryStr += " ORDER BY created_at DESC LIMIT ? OFFSET ?";
    params << limit << offset;

    QSqlQuery query(m_db);
    query.prepare(queryStr);

    for (int i = 0; i < params.size(); ++i) {
        query.bindValue(i, params[i]);
    }

    if (!query.exec()) {
        m_lastError = query.lastError().text();
        return results;
    }

    while (query.next()) {
        QJsonObject record;
        QSqlRecord sqlRecord = query.record();

        for (int i = 0; i < sqlRecord.count(); ++i) {
            QString fieldName = sqlRecord.fieldName(i);
            QVariant value = sqlRecord.value(i);

            switch (value.metaType().id()) {
            case QMetaType::QString:
                record[fieldName] = value.toString();
                break;
            case QMetaType::Int:
                record[fieldName] = value.toInt();
                break;
            case QMetaType::Double:
                record[fieldName] = value.toDouble();
                break;
            case QMetaType::Bool:
                record[fieldName] = value.toBool();
                break;
            default:
                record[fieldName] = value.toString();
                break;
            }
        }
        results.append(record);
    }

    return results;
}

int DBManager::getTotalCount() const
{
    if (!m_db.isOpen()) {
        qWarning() << "数据库未连接";
        return 0;
    }

    QSqlQuery query(m_db);
    if (!query.exec("SELECT COUNT(*) FROM waveform_records")) {
        qWarning() << "查询总数失败:" << query.lastError();
        return 0;
    }

    if (query.next()) {
        return query.value(0).toInt();
    }

    return 0;
}

// 其他函数保持简单实现
bool DBManager::updateWaveformRecord(int id, const QJsonObject& updates)
{
    qDebug() << "updateWaveformRecord called for ID:" << id;
    return false;
}

bool DBManager::deleteWaveformRecord(int id, bool softDelete)
{
    qDebug() << "deleteWaveformRecord called for ID:" << id;
    return false;
}

QJsonObject DBManager::getStatistics() const
{
    QJsonObject stats;
    stats["total_records"] = getTotalCount();
    return stats;
}
