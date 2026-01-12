#ifndef UDPANALYZER_H
#define UDPANALYZER_H

#include <QWidget>
#include <QUdpSocket>
#include <QHostAddress>
#include <QByteArray>
#include <QVector>
#include <QTimer>
#include <QFile>
#include <QTextStream>
#include <QLineEdit>
#include <QSpinBox>
#include <QTextEdit>
#include <QCheckBox>
#include <QRadioButton>
#include <QPushButton>
#include <QScrollBar>
#include <QMessageBox>
#include <QDateTime>

class UDPAnalyzer : public QWidget
{
    Q_OBJECT

public:
    explicit UDPAnalyzer(QWidget *parent = nullptr);
    ~UDPAnalyzer();

signals:
    void dataReceived(const QByteArray& data);
    void spectrumDataReady(const QVector<double>& spectrum); // 新增频谱数据信号

public slots:
    void startUDPConnection();
    void stopUDPConnection();
    void sendData(const QByteArray& data);
    void startAnalysis();    // 新增：开始分析
    void stopAnalysis();     // 新增：停止分析
    void startRecording();   // 新增：开始记录
    void stopRecording();    // 新增：停止记录

private slots:
    void onReadyRead();
    void onConnectClicked();
    void onSendClicked();
    void onClearClicked();
    void onModeChanged();
    void onAnalysisClicked();    // 新增分析按钮槽函数
    void onRecordClicked();      // 新增记录按钮槽函数
    void updateRealtimeDisplay(); // 新增实时显示更新

private:
    void setupUI();
    void setupConnections();
    void updateUIState();
    QByteArray hexStringToBytes(const QString& hexString);
    void performFFTAnalysis();   // 新增FFT分析
    void saveWaveformData();     // 新增保存数据

    // 时域频域分析相关成员变量
    QVector<double> m_timeDomainData;    // 时域数据缓冲区
    QVector<double> m_frequencyDomainData; // 频域数据
    QVector<double> m_timeAxis;          // 时间轴
    QVector<double> m_freqAxis;          // 频率轴

    QTimer *m_analysisTimer;             // 分析定时器
    QTimer *m_displayTimer;              // 显示更新定时器

    // 数据记录
    QFile *m_dataFile;
    QTextStream *m_dataStream;
    bool m_isRecording;
    bool m_isAnalyzing;

    // 分析参数
    int m_sampleRate;
    int m_bufferSize;
    int m_fftSize;

    // 统计信息
    int m_dataPointsReceived;
    double m_maxAmplitude;
    double m_minAmplitude;
    double m_peakFrequency;

    // 控件指针（移除了前向声明）
    QLineEdit *m_localIpEdit;
    QSpinBox *m_localPortSpin;
    QLineEdit *m_targetIpEdit;
    QSpinBox *m_targetPortSpin;
    QCheckBox *m_broadcastCheck;
    QRadioButton *m_hexRadio;
    QRadioButton *m_asciiRadio;
    QTextEdit *m_sendTextEdit;
    QTextEdit *m_logTextEdit;
    QPushButton *m_connectBtn;
    QPushButton *m_sendBtn;
    QPushButton *m_clearBtn;
    QCheckBox *m_autoScrollCheck;

    // 新增分析控件
    QPushButton *m_analyzeBtn;
    QPushButton *m_recordBtn;
    QSpinBox *m_sampleRateSpin;
    QSpinBox *m_bufferSizeSpin;
    QTextEdit *m_spectrumDisplay; // 简易频谱显示

    // UDP相关
    QUdpSocket *m_udpSocket;
    bool m_isConnected;

    // 统计
    int m_receiveCount;
    int m_errorCount;
};

#endif // UDPANALYZER_H
