#include "udpanalyzer.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QLabel>
#include <QPushButton>
#include <QLineEdit>
#include <QSpinBox>
#include <QTextEdit>
#include <QCheckBox>
#include <QRadioButton>
#include <QButtonGroup>
#include <QMessageBox>
#include <QDateTime>
#include <QScrollBar>
#include <QDebug>
#include <cmath>





#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

UDPAnalyzer::UDPAnalyzer(QWidget *parent)
    : QWidget(parent)
    , m_udpSocket(nullptr)
    , m_isConnected(false)
    , m_receiveCount(0)
    , m_errorCount(0)
    , m_analysisTimer(nullptr)
    , m_displayTimer(nullptr)
    , m_dataFile(nullptr)
    , m_dataStream(nullptr)
    , m_isRecording(false)
    , m_isAnalyzing(false)
    , m_sampleRate(1000)
    , m_bufferSize(1024)
    , m_fftSize(1024)
    , m_dataPointsReceived(0)
    , m_maxAmplitude(0.0)
    , m_minAmplitude(0.0)
    , m_peakFrequency(0.0)
{
    // 初始化数据缓冲区
    m_timeDomainData.resize(m_bufferSize);
    m_frequencyDomainData.resize(m_fftSize / 2);
    m_timeAxis.resize(m_bufferSize);
    m_freqAxis.resize(m_fftSize / 2);

    // 初始化时间轴和频率轴
    for (int i = 0; i < m_bufferSize; ++i) {
        m_timeAxis[i] = i / static_cast<double>(m_sampleRate);
    }
    for (int i = 0; i < m_fftSize / 2; ++i) {
        m_freqAxis[i] = i * m_sampleRate / static_cast<double>(m_fftSize);
    }

    setupUI();
    setupConnections();
    updateUIState();
}

UDPAnalyzer::~UDPAnalyzer()
{
    stopAnalysis();
    stopRecording();

    if (m_dataFile && m_dataFile->isOpen()) {
        m_dataFile->close();
    }
    delete m_dataFile;
    delete m_dataStream;

    if (m_udpSocket) {
        m_udpSocket->close();
        delete m_udpSocket;
    }
}

void UDPAnalyzer::setupUI()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);

    // ========== 网络设置组 ==========
    QGroupBox *networkGroup = new QGroupBox("UDP网络设置", this);
    QGridLayout *networkLayout = new QGridLayout(networkGroup);

    // 本地IP设置
    networkLayout->addWidget(new QLabel("本地IP:"), 0, 0);
    m_localIpEdit = new QLineEdit("127.0.0.1", networkGroup);
    networkLayout->addWidget(m_localIpEdit, 0, 1);

    networkLayout->addWidget(new QLabel("本地端口:"), 0, 2);
    m_localPortSpin = new QSpinBox(networkGroup);
    m_localPortSpin->setRange(1, 65535);
    m_localPortSpin->setValue(8888);
    networkLayout->addWidget(m_localPortSpin, 0, 3);

    // 目标IP设置
    networkLayout->addWidget(new QLabel("目标IP:"), 1, 0);
    m_targetIpEdit = new QLineEdit("127.0.0.1", networkGroup);
    networkLayout->addWidget(m_targetIpEdit, 1, 1);

    networkLayout->addWidget(new QLabel("目标端口:"), 1, 2);
    m_targetPortSpin = new QSpinBox(networkGroup);
    m_targetPortSpin->setRange(1, 65535);
    m_targetPortSpin->setValue(8888);
    networkLayout->addWidget(m_targetPortSpin, 1, 3);

    // 广播选项
    m_broadcastCheck = new QCheckBox("允许广播", networkGroup);
    networkLayout->addWidget(m_broadcastCheck, 2, 0, 1, 2);

    // 连接按钮
    m_connectBtn = new QPushButton("连接", networkGroup);
    networkLayout->addWidget(m_connectBtn, 2, 2, 1, 2);

    networkGroup->setLayout(networkLayout);
    mainLayout->addWidget(networkGroup);

    // ========== 发送设置组 ==========
    QGroupBox *sendGroup = new QGroupBox("数据发送", this);
    QVBoxLayout *sendLayout = new QVBoxLayout(sendGroup);

    // 发送格式选择
    QHBoxLayout *formatLayout = new QHBoxLayout();
    m_hexRadio = new QRadioButton("HEX", sendGroup);
    m_asciiRadio = new QRadioButton("ASCII", sendGroup);
    m_asciiRadio->setChecked(true);
    formatLayout->addWidget(m_hexRadio);
    formatLayout->addWidget(m_asciiRadio);
    formatLayout->addStretch();
    sendLayout->addLayout(formatLayout);

    // 发送文本框
    m_sendTextEdit = new QTextEdit(sendGroup);
    m_sendTextEdit->setMaximumHeight(100);
    m_sendTextEdit->setPlaceholderText("输入要发送的数据...");
    sendLayout->addWidget(m_sendTextEdit);

    // 发送按钮
    QHBoxLayout *sendBtnLayout = new QHBoxLayout();
    m_sendBtn = new QPushButton("发送", sendGroup);
    sendBtnLayout->addWidget(m_sendBtn);
    sendBtnLayout->addStretch();
    sendLayout->addLayout(sendBtnLayout);

    sendGroup->setLayout(sendLayout);
    mainLayout->addWidget(sendGroup);

    // ========== 分析参数设置组 ==========
    QGroupBox *analysisGroup = new QGroupBox("时域频域分析设置", this);
    QGridLayout *analysisLayout = new QGridLayout(analysisGroup);

    analysisLayout->addWidget(new QLabel("采样率(Hz):"), 0, 0);
    m_sampleRateSpin = new QSpinBox(analysisGroup);
    m_sampleRateSpin->setRange(100, 100000);
    m_sampleRateSpin->setValue(1000);
    analysisLayout->addWidget(m_sampleRateSpin, 0, 1);

    analysisLayout->addWidget(new QLabel("缓冲区大小:"), 0, 2);
    m_bufferSizeSpin = new QSpinBox(analysisGroup);
    m_bufferSizeSpin->setRange(256, 8192);
    m_bufferSizeSpin->setValue(1024);
    analysisLayout->addWidget(m_bufferSizeSpin, 0, 3);

    // 分析控制按钮
    m_analyzeBtn = new QPushButton("开始分析", analysisGroup);
    m_recordBtn = new QPushButton("开始记录", analysisGroup);
    QPushButton *configBtn = new QPushButton("分析配置", analysisGroup);

    analysisLayout->addWidget(m_analyzeBtn, 1, 0);
    analysisLayout->addWidget(m_recordBtn, 1, 1);
    analysisLayout->addWidget(configBtn, 1, 2);

    analysisGroup->setLayout(analysisLayout);
    mainLayout->addWidget(analysisGroup);

    // ========== 频谱显示区域 ==========
    QGroupBox *spectrumGroup = new QGroupBox("频谱分析显示", this);
    QVBoxLayout *spectrumLayout = new QVBoxLayout(spectrumGroup);

    m_spectrumDisplay = new QTextEdit(spectrumGroup);
    m_spectrumDisplay->setMaximumHeight(150);
    m_spectrumDisplay->setReadOnly(true);
    m_spectrumDisplay->setPlaceholderText("频谱分析结果将显示在这里...");
    spectrumLayout->addWidget(m_spectrumDisplay);

    spectrumGroup->setLayout(spectrumLayout);
    mainLayout->addWidget(spectrumGroup);

    // ========== 通信日志组 ==========
    QGroupBox *logGroup = new QGroupBox("通信日志", this);
    QVBoxLayout *logLayout = new QVBoxLayout(logGroup);

    m_logTextEdit = new QTextEdit(logGroup);
    m_logTextEdit->setReadOnly(true);
    m_logTextEdit->setMaximumHeight(200);
    logLayout->addWidget(m_logTextEdit);

    // 日志控制按钮
    QHBoxLayout *logBtnLayout = new QHBoxLayout();
    m_clearBtn = new QPushButton("清空日志", logGroup);
    m_autoScrollCheck = new QCheckBox("自动滚动", logGroup);
    m_autoScrollCheck->setChecked(true);
    logBtnLayout->addWidget(m_clearBtn);
    logBtnLayout->addWidget(m_autoScrollCheck);
    logBtnLayout->addStretch();
    logLayout->addLayout(logBtnLayout);

    logGroup->setLayout(logLayout);
    mainLayout->addWidget(logGroup);

    setLayout(mainLayout);
}

void UDPAnalyzer::setupConnections()
{
    // 检查所有控件是否已初始化
    if (!m_connectBtn || !m_sendBtn || !m_clearBtn || !m_logTextEdit) {
        qDebug() << "错误：控件未初始化！";
        return;
    }

    // 网络连接相关
    connect(m_connectBtn, &QPushButton::clicked,
            this, &UDPAnalyzer::onConnectClicked);
    connect(m_sendBtn, &QPushButton::clicked,
            this, &UDPAnalyzer::onSendClicked);
    connect(m_clearBtn, &QPushButton::clicked,
            m_logTextEdit, &QTextEdit::clear);
    connect(m_broadcastCheck, &QCheckBox::stateChanged,
            this, &UDPAnalyzer::onModeChanged);

    // 分析相关
    connect(m_analyzeBtn, &QPushButton::clicked,
            this, &UDPAnalyzer::onAnalysisClicked);
    connect(m_recordBtn, &QPushButton::clicked,
            this, &UDPAnalyzer::onRecordClicked);

    // 创建定时器
    m_analysisTimer = new QTimer(this);
    m_displayTimer = new QTimer(this);

    connect(m_analysisTimer, &QTimer::timeout,
            this, &UDPAnalyzer::performFFTAnalysis);
    connect(m_displayTimer, &QTimer::timeout,
            this, &UDPAnalyzer::updateRealtimeDisplay);
}

// 新增：分析按钮点击处理
void UDPAnalyzer::onAnalysisClicked()
{
    if (!m_isAnalyzing) {
        startAnalysis();
    } else {
        stopAnalysis();
    }
}

// 新增：记录按钮点击处理
void UDPAnalyzer::onRecordClicked()
{
    if (!m_isRecording) {
        startRecording();
    } else {
        stopRecording();
    }
}

// 新增：开始时域频域分析
void UDPAnalyzer::startAnalysis()
{
    // 更新分析参数
    m_sampleRate = m_sampleRateSpin->value();
    m_bufferSize = m_bufferSizeSpin->value();
    m_fftSize = 1024; // 固定FFT大小

    // 重新初始化缓冲区
    m_timeDomainData.resize(m_bufferSize);
    m_timeDomainData.fill(0.0);
    m_frequencyDomainData.resize(m_fftSize / 2);
    m_frequencyDomainData.fill(0.0);

    // 重新计算时间轴
    m_timeAxis.resize(m_bufferSize);
    for (int i = 0; i < m_bufferSize; ++i) {
        m_timeAxis[i] = i / static_cast<double>(m_sampleRate);
    }

    // 启动定时器
    m_analysisTimer->start(100); // 每100ms执行一次FFT分析
    m_displayTimer->start(50);   // 每50ms更新一次显示

    m_isAnalyzing = true;
    m_analyzeBtn->setText("停止分析");
    m_analyzeBtn->setStyleSheet("background-color: #f44336; color: white;");

    m_logTextEdit->append(QString("[%1] 时域频域分析已启动").arg(
        QDateTime::currentDateTime().toString("hh:mm:ss")));
}

// 新增：停止分析
void UDPAnalyzer::stopAnalysis()
{
    if (m_analysisTimer->isActive()) {
        m_analysisTimer->stop();
    }
    if (m_displayTimer->isActive()) {
        m_displayTimer->stop();
    }

    m_isAnalyzing = false;
    m_analyzeBtn->setText("开始分析");
    m_analyzeBtn->setStyleSheet("background-color: #4CAF50; color: white;");

    m_logTextEdit->append(QString("[%1] 时域频域分析已停止").arg(
        QDateTime::currentDateTime().toString("hh:mm:ss")));
}

// 新增：开始记录数据
void UDPAnalyzer::startRecording()
{
    QString filename = QDateTime::currentDateTime().toString("yyyyMMdd_hhmmss") + "_udp_data.csv";
    m_dataFile = new QFile(filename);

    if (!m_dataFile->open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::critical(this, "错误", "无法创建数据文件");
        delete m_dataFile;
        m_dataFile = nullptr;
        return;
    }

    m_dataStream = new QTextStream(m_dataFile);
    *m_dataStream << "Timestamp,DataHex,Amplitude,Frequency,PeakFreq,MaxAmp,MinAmp\n";
    m_isRecording = true;
    m_recordBtn->setText("停止记录");
    m_recordBtn->setStyleSheet("background-color: #f44336; color: white;");

    m_logTextEdit->append(QString("[%1] 数据记录已启动: %2").arg(
                                                                QDateTime::currentDateTime().toString("hh:mm:ss")).arg(filename));
}

// 新增：停止记录
void UDPAnalyzer::stopRecording()
{
    if (m_isRecording && m_dataFile) {
        m_isRecording = false;
        m_dataFile->close();
        delete m_dataStream;
        m_dataStream = nullptr;
        delete m_dataFile;
        m_dataFile = nullptr;

        m_recordBtn->setText("开始记录");
        m_recordBtn->setStyleSheet("background-color: #4CAF50; color: white;");

        m_logTextEdit->append(QString("[%1] 数据记录已停止").arg(
            QDateTime::currentDateTime().toString("hh:mm:ss")));
    }
}



// 修改原有的onReadyRead函数，添加数据分析
void UDPAnalyzer::onReadyRead()
{
    while (m_udpSocket && m_udpSocket->hasPendingDatagrams()) {
        QByteArray datagram;
        datagram.resize(m_udpSocket->pendingDatagramSize());

        QHostAddress sender;
        quint16 senderPort;
        m_udpSocket->readDatagram(datagram.data(), datagram.size(), &sender, &senderPort);

        m_receiveCount += datagram.size();
        m_dataPointsReceived++;

        // 实时数据分析处理
        if (m_isAnalyzing && datagram.size() >= 2) {
            // 解析UDP数据为数值（这里假设数据为16位有符号整数）
            for (int i = 0; i < datagram.size() - 1; i += 2) {
                int16_t value = static_cast<int16_t>(
                    (static_cast<uint8_t>(datagram[i]) << 8) |
                    static_cast<uint8_t>(datagram[i + 1])
                    );

                // 归一化到[-1, 1]范围
                double normalizedValue = value / 32768.0;

                // 更新时域数据缓冲区（滚动更新）
                if (m_timeDomainData.size() >= m_bufferSize) {
                    m_timeDomainData.pop_front();
                }
                m_timeDomainData.append(normalizedValue);

                // 更新统计信息
                if (normalizedValue > m_maxAmplitude) m_maxAmplitude = normalizedValue;
                if (normalizedValue < m_minAmplitude) m_minAmplitude = normalizedValue;
            }
        }

        // 记录数据到文件（如果正在记录）
        if (m_isRecording && m_dataStream) {
            QDateTime currentTime = QDateTime::currentDateTime();
            *m_dataStream << currentTime.toString("yyyy-MM-dd hh:mm:ss.zzz") << ","
                          << datagram.toHex().toUpper() << ","
                          << "0" << "," // 幅度占位
                          << "0" << "," // 频率占位
                          << m_peakFrequency << ","
                          << m_maxAmplitude << ","
                          << m_minAmplitude << "\n";
        }

        QString displayText = datagram.toHex(' ').toUpper();
        m_logTextEdit->append(QString("[%1] 接收来自 %2:%3: %4")
                                  .arg(QDateTime::currentDateTime().toString("hh:mm:ss"))
                                  .arg(sender.toString())
                                  .arg(senderPort)
                                  .arg(displayText));

        emit dataReceived(datagram);

        if (m_autoScrollCheck->isChecked()) {
            QScrollBar *scrollbar = m_logTextEdit->verticalScrollBar();
            scrollbar->setValue(scrollbar->maximum());
        }
    }
}

// 新增：FFT分析实现
void UDPAnalyzer::performFFTAnalysis()
{
    if (m_timeDomainData.size() < 2) return;

    int n = qMin(m_timeDomainData.size(), m_fftSize);

    // 应用汉宁窗减少频谱泄漏
    QVector<double> windowedData(n);
    double windowSum = 0.0;

    for (int i = 0; i < n; ++i) {
        double window = 0.5 * (1 - cos(2 * M_PI * i / (n - 1)));
        windowedData[i] = m_timeDomainData[i] * window;
        windowSum += window;
    }

    // 简单的DFT实现（实际项目可以使用FFTW等专业库）
    m_frequencyDomainData.fill(0.0, m_fftSize / 2);

    for (int k = 0; k < m_fftSize / 2; ++k) {
        double real = 0.0;
        double imag = 0.0;

        for (int t = 0; t < n; ++t) {
            double angle = 2 * M_PI * k * t / n;
            real += windowedData[t] * cos(angle);
            imag -= windowedData[t] * sin(angle);
        }

        // 计算幅度并转换为dB
        double magnitude = sqrt(real * real + imag * imag) / (n * windowSum);
        m_frequencyDomainData[k] = 20 * log10(magnitude + 1e-10);
    }

    // 寻找峰值频率
    m_peakFrequency = 0.0;
    double maxMagnitude = -1000.0;
    for (int i = 1; i < m_frequencyDomainData.size() - 1; ++i) {
        if (m_frequencyDomainData[i] > maxMagnitude) {
            maxMagnitude = m_frequencyDomainData[i];
            m_peakFrequency = i * m_sampleRate / static_cast<double>(m_fftSize);
        }
    }

    emit spectrumDataReady(m_frequencyDomainData);
}

// 新增：实时显示更新
void UDPAnalyzer::updateRealtimeDisplay()
{
    // 更新频谱显示
    QString spectrumInfo;
    spectrumInfo += QString("峰值频率: %1 Hz\n").arg(m_peakFrequency, 0, 'f', 1);
    spectrumInfo += QString("最大幅度: %1\n").arg(m_maxAmplitude, 0, 'f', 3);
    spectrumInfo += QString("最小幅度: %1\n").arg(m_minAmplitude, 0, 'f', 3);
    spectrumInfo += QString("数据点数: %1\n\n").arg(m_dataPointsReceived);

    // 显示前10个频率点的幅度
    spectrumInfo += "频率谱(前10个点):\n";
    for (int i = 0; i < qMin(10, m_frequencyDomainData.size()); ++i) {
        spectrumInfo += QString("%1Hz: %2 dB\n").arg(i * m_sampleRate / 1024.0, 0, 'f', 1)
        .arg(m_frequencyDomainData[i], 0, 'f', 1);
    }

    m_spectrumDisplay->setPlainText(spectrumInfo);
}

// 其余原有函数保持不变...
void UDPAnalyzer::onConnectClicked() { /* 原有实现 */ }
void UDPAnalyzer::onSendClicked() { /* 原有实现 */ }
void UDPAnalyzer::onClearClicked() { /* 原有实现 */ }
void UDPAnalyzer::onModeChanged() { /* 原有实现 */ }
QByteArray UDPAnalyzer::hexStringToBytes(const QString& hexString) { /* 原有实现 */ }
void UDPAnalyzer::updateUIState() { /* 原有实现 */ }
