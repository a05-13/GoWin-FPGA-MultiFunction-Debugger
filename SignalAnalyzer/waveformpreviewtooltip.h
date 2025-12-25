// waveformpreviewtooltip.h
#ifndef WAVEFORMPREVIEWTOOLTIP_H
#define WAVEFORMPREVIEWTOOLTIP_H

#include <QWidget>
#include <QVector>
#include <QFile>
class QLabel;
class QTimer;

class WaveformPreviewTooltip : public QWidget
{
    Q_OBJECT

public:
    explicit WaveformPreviewTooltip(QWidget *parent = nullptr);
    ~WaveformPreviewTooltip();

    void setPreviewData(const QVector<int> &data, const QString &title = "");
    void setRecordInfo(const QString &name, int pointCount, int bitWidth, const QString &mode);

public slots:
    void showTooltip(const QPoint &globalPos, int recordId);
    void hideTooltip();

protected:
    void paintEvent(QPaintEvent *event) override;

private slots:
    void loadPreviewData(int recordId);

private:
    void setupUI();
    QVector<int> generatePreviewWaveform(const QVector<int> &fullData, int maxPoints = 100);
    QVector<int> loadWaveformDataFromFile(const QString& filePath, int maxPoints = 100);
    QLabel *m_titleLabel;
    QWidget *m_previewCanvas;
    QLabel *m_infoLabel;
    QTimer *m_hideTimer;

    QVector<int> m_previewData;
    int m_recordId;
    QString m_waveformName;
    int m_pointCount;
    int m_bitWidth;
    QString m_curveMode;
};

#endif // WAVEFORMPREVIEWTOOLTIP_H
