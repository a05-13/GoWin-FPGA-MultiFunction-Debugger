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
    // 构造函数
    qDebug() << "DBManager created";
}

DBManager::~DBManager()
{
    // 析构函数
    qDebug() << "DBManager destroyed";

    // 关闭数据库连接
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
    // 🔴 关键修改：使用SQLite
    m_db = QSqlDatabase::addDatabase("QSQLITE");
    m_db.setDatabaseName("signal_analyzer.db");  // 单个文件

    if (!m_db.open()) {
        m_lastError = m_db.lastError().text();
        qCritical() << "数据库连接失败:" << m_lastError;
        return false;
    }

    qInfo() << "✅ SQLite数据库连接成功！";

    // 初始化表结构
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

    // 🔴 关键修改：使用SQLite的语法
    QString createTable = R"(
        CREATE TABLE IF NOT EXISTS waveform_records (
            id INTEGER PRIMARY KEY AUTOINCREMENT,  -- AUTOINCREMENT (不是 AUTO_INCREMENT)
            name TEXT NOT NULL,
            description TEXT,
            file_path TEXT UNIQUE,
            file_hash TEXT,
            point_count INTEGER DEFAULT 0,
            bit_width INTEGER DEFAULT 16,
            curve_mode TEXT DEFAULT 'smooth',
            control_points INTEGER DEFAULT 0,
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

    // 🔴 修复：使用Qt6的正确方式获取JSON值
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

    // 1. 先检查 file_path 是否已存在
    QSqlQuery checkQuery(m_db);
    checkQuery.prepare("SELECT id FROM waveform_records WHERE file_path = ?");
    checkQuery.addBindValue(filePath);

    if (checkQuery.exec() && checkQuery.next()) {
        int existingId = checkQuery.value(0).toInt();
        qDebug() << "⚠️ 文件已存在，返回现有ID:" << existingId;
        return existingId;
    }

    // 2. 如果不存在，插入新记录
    QSqlQuery query(m_db);
    query.prepare(
        "INSERT INTO waveform_records "
        "(name, description, file_path, file_hash, point_count, bit_width, curve_mode, control_points) "
        "VALUES (?, ?, ?, ?, ?, ?, ?, ?)"
        );

    // 🔴 关键修复：使用Qt6的正确方式
    query.addBindValue(name);  // name
    query.addBindValue(record.value("description").toString(""));  // description
    query.addBindValue(filePath);  // file_path
    query.addBindValue(record.value("file_hash").toString(""));  // file_hash
    query.addBindValue(record.value("point_count").toInt(0));  // point_count
    query.addBindValue(record.value("bit_width").toInt(16));  // bit_width
    query.addBindValue(record.value("curve_mode").toString("smooth"));  // curve_mode
    query.addBindValue(record.value("control_points").toInt(0));  // control_points

    if (!query.exec()) {
        m_lastError = query.lastError().text();
        qWarning() << "保存波形记录失败:" << m_lastError;
        return -1;
    }

    int id = query.lastInsertId().toInt();
    qDebug() << "✅ 保存波形记录成功，ID:" << id;
    return id;
}
QJsonObject DBManager::getWaveformRecord(int id)
{
    QJsonObject result;

    if (!m_db.isOpen() || id <= 0) {
        m_lastError = "参数无效或数据库未连接";
        return result;
    }

    QSqlQuery query(m_db);
    query.prepare("SELECT * FROM waveform_records WHERE id = ? AND is_deleted = FALSE");
    query.addBindValue(id);

    if (!query.exec()) {
        m_lastError = query.lastError().text();
        return result;
    }

    if (query.next()) {
        QSqlRecord record = query.record();
        for (int i = 0; i < record.count(); ++i) {
            QString fieldName = record.fieldName(i);
            QVariant value = record.value(i);

            if (value.type() == QVariant::String) {
                result[fieldName] = value.toString();
            } else if (value.type() == QVariant::Int) {
                result[fieldName] = value.toInt();
            } else if (value.type() == QVariant::Double) {
                result[fieldName] = value.toDouble();
            } else if (value.type() == QVariant::Bool) {
                result[fieldName] = value.toBool();
            } else if (value.type() == QVariant::DateTime) {
                result[fieldName] = value.toDateTime().toString("yyyy-MM-dd hh:mm:ss");
            }
        }
    }

    return result;
}

QVector<QJsonObject> DBManager::searchWaveformRecords(const QString& keyword,
                                                      const QString& tag,
                                                      int limit, int offset)
{
    QVector<QJsonObject> results;

    if (!m_db.isOpen()) {
        m_lastError = "数据库未连接";
        return results;
    }

    QString queryStr = "SELECT * FROM waveform_records WHERE is_deleted = FALSE";
    QVariantList params;

    if (!keyword.isEmpty()) {
        queryStr += " AND (name LIKE ? OR description LIKE ?)";
        params << "%" + keyword + "%" << "%" + keyword + "%";
    }

    if (!tag.isEmpty()) {
        queryStr += " AND JSON_CONTAINS(tags, ?)";
        params << QString("\"%1\"").arg(tag);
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
        QSqlRecord sqlRecord = query.record();  // ✅ 有完整定义

        for (int i = 0; i < sqlRecord.count(); ++i) {
            QString fieldName = sqlRecord.fieldName(i);
            QVariant value = sqlRecord.value(i);

            // ✅ 使用 Qt6 的 metaType() 替代 type()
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

// 其他函数的实现保持占位符不变，先实现核心功能
bool DBManager::updateWaveformRecord(int id, const QJsonObject& updates)
{
    qDebug() << "updateWaveformRecord called";
    // 暂时返回false，后续实现
    return false;
}

bool DBManager::deleteWaveformRecord(int id, bool softDelete)
{
    qDebug() << "deleteWaveformRecord called";
    // 暂时返回false，后续实现
    return false;
}

int DBManager::getTotalCount() const
{
    if (!m_db.isOpen()) {
        qWarning() << "数据库未连接";
        return 0;  // 返回0而不是-1
    }

    QSqlQuery query(m_db);
    if (!query.exec("SELECT COUNT(*) FROM waveform_records")) {
        qWarning() << "查询总数失败:" << query.lastError();
        return 0;
    }

    if (query.next()) {
        int count = query.value(0).toInt();
        qDebug() << "总记录数查询结果:" << count;
        return count;
    }

    return 0;
}

QJsonObject DBManager::getStatistics() const
{
    QJsonObject stats;
    // 暂时返回空对象
    return stats;
}
QJsonObject DBManager::getWaveformRecordById(int recordId)
{
    QJsonObject record;

    if (!m_db.isOpen()) {
        m_lastError = "数据库未连接";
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

            if (value.typeId() == QMetaType::QString) {
                record[fieldName] = value.toString();
            } else if (value.typeId() == QMetaType::Int) {
                record[fieldName] = value.toInt();
            } else if (value.typeId() == QMetaType::Double) {
                record[fieldName] = value.toDouble();
            } else {
                record[fieldName] = value.toString();
            }
        }
    }

    return record;
}
