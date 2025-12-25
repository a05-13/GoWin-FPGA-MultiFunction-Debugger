#include "waveformmanager.h"
#include "dbmanager.h"
#include <QFile>
#include <QDir>
#include <QTextStream>
#include <QCryptographicHash>
#include <QDebug>
#include <QJsonArray>
#include <QJsonDocument>

WaveformManager::WaveformManager(QObject* parent)
    : QObject(parent)
{
    // 确保存储目录存在
    QDir dir(getWaveformStoragePath());
    if (!dir.exists()) {
        dir.mkpath(".");
    }
}

bool WaveformManager::saveWaveformDual(const QString& name,
                                       const QVector<int>& data,
                                       int bitWidth,
                                       const QString& curveMode,
                                       int controlPoints,
                                       const QString& description)
{
    // TODO: 实现双重保存逻辑
    // 1. 保存到本地文件
    // 2. 保存到数据库

    qDebug() << "saveWaveformDual called with name:" << name
             << "data size:" << data.size()
             << "bitWidth:" << bitWidth;

    // 临时返回false，待实现
    return false;
}

QVector<QJsonObject> WaveformManager::getAllWaveforms()
{
    // TODO: 从数据库获取所有波形记录
    QVector<QJsonObject> result;

    DBManager* db = DBManager::instance();
    if (db) {
        result = db->searchWaveformRecords("");
    }

    return result;
}

QJsonObject WaveformManager::getWaveformById(int id)
{
    // TODO: 根据ID获取波形记录
    QJsonObject result;

    DBManager* db = DBManager::instance();
    if (db) {
        result = db->getWaveformRecordById(id);
    }

    return result;
}

QVector<int> WaveformManager::loadWaveformData(int id)
{
    // TODO: 根据ID从本地文件加载波形数据
    QVector<int> data;

    // 1. 从数据库获取文件路径
    QJsonObject record = getWaveformById(id);
    if (!record.isEmpty()) {
        QString filePath = record.value("file_path").toString();
        if (!filePath.isEmpty()) {
            data = loadFromLocalFile(filePath);
        }
    }

    return data;
}

bool WaveformManager::renameWaveform(int id, const QString& newName)
{
    // TODO: 重命名波形记录
    qDebug() << "renameWaveform called, id:" << id << "newName:" << newName;

    DBManager* db = DBManager::instance();
    if (!db) {
        emit databaseError("Database not available");
        return false;
    }

    QJsonObject updates;
    updates["name"] = newName;

    bool success = db->updateWaveformRecord(id, updates);
    if (!success) {
        emit databaseError(db->lastError());
    }

    return success;
}

bool WaveformManager::updateWaveformTags(int id, const QStringList& tags)
{
    // TODO: 更新波形标签
    qDebug() << "updateWaveformTags called, id:" << id << "tags:" << tags;

    DBManager* db = DBManager::instance();
    if (!db) {
        emit databaseError("Database not available");
        return false;
    }

    QJsonArray tagsArray;
    for (const QString& tag : tags) {
        tagsArray.append(tag);
    }

    QJsonObject updates;
    updates["tags"] = tagsArray;

    bool success = db->updateWaveformRecord(id, updates);
    if (!success) {
        emit databaseError(db->lastError());
    }

    return success;
}

bool WaveformManager::deleteWaveform(int id)
{
    // TODO: 删除波形记录（软删除）
    qDebug() << "deleteWaveform called, id:" << id;

    DBManager* db = DBManager::instance();
    if (!db) {
        emit databaseError("Database not available");
        return false;
    }

    bool success = db->deleteWaveformRecord(id, true);
    if (success) {
        emit waveformDeleted(id);
    } else {
        emit databaseError(db->lastError());
    }

    return success;
}

QString WaveformManager::generateFileName(const QString& name) const
{
    // TODO: 生成唯一的文件名
    // 基于名称和时间戳
    QString timestamp = QDateTime::currentDateTime().toString("yyyyMMdd_hhmmss_zzz");
    QString sanitizedName = name;

    // 移除文件名中的非法字符
    sanitizedName = sanitizedName.replace(QRegularExpression("[\\\\/:*?\"<>|]"), "_");
    sanitizedName = sanitizedName.replace(" ", "_");

    return QString("%1_%2.wf").arg(sanitizedName).arg(timestamp);
}

QString WaveformManager::getWaveformStoragePath() const
{
    // TODO: 获取波形存储路径
    // 可以使用相对路径或绝对路径
    QString basePath = QDir::currentPath();
    return QDir::cleanPath(basePath + "/" + m_storagePath);
}

bool WaveformManager::saveToLocalFile(const QString& filePath, const QVector<int>& data)
{
    // TODO: 将波形数据保存到本地文件
    qDebug() << "saveToLocalFile called, filePath:" << filePath
             << "data size:" << data.size();

    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        qWarning() << "Cannot open file for writing:" << filePath
                   << "Error:" << file.errorString();
        return false;
    }

    QTextStream out(&file);
    out.setEncoding(QStringConverter::Utf8);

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

QVector<int> WaveformManager::loadFromLocalFile(const QString& filePath)
{
    // TODO: 从本地文件加载波形数据
    qDebug() << "loadFromLocalFile called, filePath:" << filePath;

    QVector<int> data;
    QFile file(filePath);

    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qWarning() << "Cannot open file for reading:" << filePath
                   << "Error:" << file.errorString();
        return data;
    }

    QTextStream in(&file);
    in.setEncoding(QStringConverter::Utf8);
    QString content = in.readAll();
    file.close();

    // 解析数据（简单的CSV格式）
    QStringList numbers = content.split(QRegularExpression("[,\\s]+"), Qt::SkipEmptyParts);

    for (const QString& numStr : numbers) {
        bool ok;
        int value = numStr.toInt(&ok);
        if (ok) {
            data.append(value);
        }
    }

    return data;
}

QString WaveformManager::calculateFileHash(const QString& filePath) const
{
    // TODO: 计算文件哈希值（用于去重）
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        return QString();
    }

    QCryptographicHash hash(QCryptographicHash::Sha256);
    if (hash.addData(&file)) {
        return QString(hash.result().toHex());
    }

    return QString();
}
