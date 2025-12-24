// waveformmanager.h
#ifndef WAVEFORMMANAGER_H
#define WAVEFORMMANAGER_H

#include <QObject>
#include <QVector>
#include <QJsonObject>

class WaveformManager : public QObject
{
    Q_OBJECT
public:
    explicit WaveformManager(QObject* parent = nullptr);

    // 双重保存
    bool saveWaveformDual(const QString& name,
                          const QVector<int>& data,
                          int bitWidth,
                          const QString& curveMode,
                          int controlPoints,
                          const QString& description = "");

    // 查询
    QVector<QJsonObject> getAllWaveforms();
    QJsonObject getWaveformById(int id);
    QVector<int> loadWaveformData(int id);

    // 管理
    bool renameWaveform(int id, const QString& newName);
    bool updateWaveformTags(int id, const QStringList& tags);
    bool deleteWaveform(int id);

signals:
    void waveformSaved(int id, const QString& name);
    void waveformDeleted(int id);
    void databaseError(const QString& error);

private:
    QString generateFileName(const QString& name) const;
    QString getWaveformStoragePath() const;
    bool saveToLocalFile(const QString& filePath, const QVector<int>& data);
    QVector<int> loadFromLocalFile(const QString& filePath);

    QString calculateFileHash(const QString& filePath) const;
    QString m_storagePath = "waveform_data/";
};


#endif
