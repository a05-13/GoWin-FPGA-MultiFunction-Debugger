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

bool DBManager::connectToDatabase(const QString& host, const QString& dbName,
                                  const QString& user, const QString& password)
{
    qDebug() << "正在连接数据库..."
             << "主机:" << host
             << "数据库:" << dbName
             << "用户:" << user;

    // 检查驱动是否可用
    if (!QSqlDatabase::isDriverAvailable("QMYSQL")) {
        m_lastError = "QMYSQL驱动不可用！";
        qCritical() << m_lastError;
        qDebug() << "可用驱动:" << QSqlDatabase::drivers();
        return false;
    }

    // 如果已有连接，先关闭
    if (m_db.isOpen()) {
        m_db.close();
    }

    // 创建新的数据库连接
    m_db = QSqlDatabase::addDatabase("QMYSQL");
    m_db.setHostName(host);
    m_db.setDatabaseName(dbName);
    m_db.setUserName(user);
    m_db.setPassword(password);

    // 设置连接选项
    m_db.setConnectOptions("MYSQL_OPT_CONNECT_TIMEOUT=5");

    if (!m_db.open()) {
        m_lastError = m_db.lastError().text();
        qCritical() << "数据库连接失败:" << m_lastError;
        return false;
    }

    qInfo() << "✅ 数据库连接成功！";

    // 设置字符集
    QSqlQuery query(m_db);
    query.exec("SET NAMES 'utf8mb4'");
    query.exec("SET CHARACTER SET utf8mb4");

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

    QSqlQuery query(m_db);

    // 创建波形记录表（如果不存在）
    QString createTable = R"(
        CREATE TABLE IF NOT EXISTS waveform_records (
            id INT PRIMARY KEY AUTO_INCREMENT,
            name VARCHAR(255) NOT NULL,
            description TEXT,
            file_path VARCHAR(500) NOT NULL,
            file_hash VARCHAR(64) UNIQUE,
            point_count INT NOT NULL DEFAULT 0,
            bit_width INT NOT NULL DEFAULT 16,
            curve_mode ENUM('smooth', 'polyline') DEFAULT 'smooth',
            control_points INT NOT NULL DEFAULT 0,
            created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
            updated_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
            tags JSON,
            is_favorite BOOLEAN DEFAULT FALSE,
            is_deleted BOOLEAN DEFAULT FALSE
        ) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4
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

    // 验证必要字段
    if (!record.contains("name") || !record.contains("file_path")) {
        m_lastError = "缺少必要字段: name 或 file_path";
        return -1;
    }

    QSqlQuery query(m_db);
    query.prepare(
        "INSERT INTO waveform_records "
        "(name, description, file_path, file_hash, point_count, bit_width, curve_mode, control_points) "
        "VALUES (?, ?, ?, ?, ?, ?, ?, ?)"
        );

    // 🔴 修复：正确获取JSON值
    query.addBindValue(record.value("name").toString());

    QJsonValue descVal = record.value("description");
    query.addBindValue(descVal.isUndefined() ? "" : descVal.toString());

    query.addBindValue(record.value("file_path").toString());

    QJsonValue hashVal = record.value("file_hash");
    query.addBindValue(hashVal.isUndefined() ? "" : hashVal.toString());

    QJsonValue pointCountVal = record.value("point_count");
    query.addBindValue(pointCountVal.isUndefined() ? 0 : pointCountVal.toInt());

    QJsonValue bitWidthVal = record.value("bit_width");
    query.addBindValue(bitWidthVal.isUndefined() ? 16 : bitWidthVal.toInt());

    QJsonValue curveModeVal = record.value("curve_mode");
    query.addBindValue(curveModeVal.isUndefined() ? "smooth" : curveModeVal.toString());

    QJsonValue controlPointsVal = record.value("control_points");
    query.addBindValue(controlPointsVal.isUndefined() ? 0 : controlPointsVal.toInt());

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
        return -1;
    }

    QSqlQuery query(m_db);
    query.prepare("SELECT COUNT(*) FROM waveform_records WHERE is_deleted = FALSE");

    if (!query.exec() || !query.next()) {
        return -1;
    }

    return query.value(0).toInt();
}

QJsonObject DBManager::getStatistics() const
{
    QJsonObject stats;
    // 暂时返回空对象
    return stats;
}
