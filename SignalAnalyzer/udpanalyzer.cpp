//有窗口就行，可以不真正的完成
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

UDPAnalyzer::UDPAnalyzer(QWidget *parent)
    : QWidget(parent)
    , m_udpSocket(nullptr)
    , m_isConnected(false)
    , m_receiveCount(0)
    , m_errorCount(0)
{
    setupUI();
    setupConnections();
    updateUIState();
}

UDPAnalyzer::~UDPAnalyzer()
{
    if (m_udpSocket) {
        m_udpSocket->close();
        delete m_udpSocket;
    }
}

void UDPAnalyzer::setupUI()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);

    // 网络设置组
    QGroupBox *networkGroup = new QGroupBox("UDP网络设置", this);
    QGridLayout *networkLayout = new QGridLayout(networkGroup);

    // 本地设置
    networkLayout->addWidget(new QLabel("本地IP:"), 0, 0);
    m_localIpEdit = new QLineEdit("127.0.0.1", networkGroup);
    networkLayout->addWidget(m_localIpEdit, 0, 1);

    networkLayout->addWidget(new QLabel("本地端口:"), 0, 2);
    m_localPortSpin = new QSpinBox(networkGroup);
    m_localPortSpin->setRange(1, 65535);
    m_localPortSpin->setValue(6102);
    networkLayout->addWidget(m_localPortSpin, 0, 3);

    // 目标设置
    networkLayout->addWidget(new QLabel("目标IP:"), 1, 0);
    m_targetIpEdit = new QLineEdit("127.0.0.1", networkGroup);
    networkLayout->addWidget(m_targetIpEdit, 1, 1);

    networkLayout->addWidget(new QLabel("目标端口:"), 1, 2);
    m_targetPortSpin = new QSpinBox(networkGroup);
    m_targetPortSpin->setRange(1, 65535);
    m_targetPortSpin->setValue(5000);
    networkLayout->addWidget(m_targetPortSpin, 1, 3);

    // 广播选项
    m_broadcastCheck = new QCheckBox("允许广播", networkGroup);
    networkLayout->addWidget(m_broadcastCheck, 2, 0, 1, 2);

    networkGroup->setLayout(networkLayout);
    mainLayout->addWidget(networkGroup);

    // 发送设置组
    QGroupBox *sendGroup = new QGroupBox("数据发送", this);
    QVBoxLayout *sendLayout = new QVBoxLayout(sendGroup);

    // 发送格式选择
    QHBoxLayout *formatLayout = new QHBoxLayout();
    formatLayout->addWidget(new QLabel("发送格式:"));
    m_hexRadio = new QRadioButton("十六进制", sendGroup);
    m_asciiRadio = new QRadioButton("ASCII", sendGroup);
    m_hexRadio->setChecked(true);

    formatLayout->addWidget(m_hexRadio);
    formatLayout->addWidget(m_asciiRadio);
    formatLayout->addStretch();
    sendLayout->addLayout(formatLayout);

    // 发送数据输入
    sendLayout->addWidget(new QLabel("发送数据:"));
    m_sendTextEdit = new QTextEdit(sendGroup);
    m_sendTextEdit->setMaximumHeight(80);
    m_sendTextEdit->setPlaceholderText("输入要发送的数据...\n十六进制格式示例: 01 02 AA FF\nASCII格式示例: Hello World");
    sendLayout->addWidget(m_sendTextEdit);

    // 发送按钮
    QHBoxLayout *sendBtnLayout = new QHBoxLayout();
    m_connectBtn = new QPushButton("连接", sendGroup);
    m_sendBtn = new QPushButton("发送", sendGroup);
    m_sendBtn->setEnabled(false);
    m_clearBtn = new QPushButton("清空", sendGroup);

    sendBtnLayout->addWidget(m_connectBtn);
    sendBtnLayout->addWidget(m_sendBtn);
    sendBtnLayout->addWidget(m_clearBtn);
    sendBtnLayout->addStretch();
    sendLayout->addLayout(sendBtnLayout);

    sendGroup->setLayout(sendLayout);
    mainLayout->addWidget(sendGroup);

    // 日志显示组
    QGroupBox *logGroup = new QGroupBox("通信日志", this);
    QVBoxLayout *logLayout = new QVBoxLayout(logGroup);

    // 显示选项
    QHBoxLayout *displayLayout = new QHBoxLayout();
    QRadioButton *showHex = new QRadioButton("十六进制", logGroup);
    QRadioButton *showAscii = new QRadioButton("ASCII", logGroup);
    showHex->setChecked(true);
    m_autoScrollCheck = new QCheckBox("自动滚动", logGroup);
    m_autoScrollCheck->setChecked(true);

    displayLayout->addWidget(showHex);
    displayLayout->addWidget(showAscii);
    displayLayout->addStretch();
    displayLayout->addWidget(m_autoScrollCheck);
    logLayout->addLayout(displayLayout);

    // 日志显示区域
    m_logTextEdit = new QTextEdit(logGroup);
    m_logTextEdit->setMaximumHeight(200);
    logLayout->addWidget(m_logTextEdit);

    // 统计信息
    QHBoxLayout *statsLayout = new QHBoxLayout();
    QLabel *receiveLabel = new QLabel("接收: 0 字节", logGroup);
    QLabel *errorLabel = new QLabel("错误: 0", logGroup);

    statsLayout->addWidget(receiveLabel);
    statsLayout->addStretch();
    statsLayout->addWidget(errorLabel);
    logLayout->addLayout(statsLayout);

    logGroup->setLayout(logLayout);
    mainLayout->addWidget(logGroup);

    setLayout(mainLayout);
}

void UDPAnalyzer::setupConnections()
{
    connect(m_connectBtn, &QPushButton::clicked, this, &UDPAnalyzer::onConnectClicked);
    connect(m_sendBtn, &QPushButton::clicked, this, &UDPAnalyzer::onSendClicked);
    connect(m_clearBtn, &QPushButton::clicked, m_logTextEdit, &QTextEdit::clear);
}

void UDPAnalyzer::onConnectClicked()
{
    if (!m_isConnected) {
        startUDPConnection();
    } else {
        stopUDPConnection();
    }
}

void UDPAnalyzer::onSendClicked()
{
    QString text = m_sendTextEdit->toPlainText().trimmed();
    if (text.isEmpty()) {
        QMessageBox::warning(this, "发送错误", "请输入要发送的数据");
        return;
    }

    QByteArray data;
    if (m_hexRadio->isChecked()) {
        data = hexStringToBytes(text);
    } else {
        data = text.toUtf8();
    }

    if (!data.isEmpty()) {
        sendData(data);
    }
}

void UDPAnalyzer::startUDPConnection()
{
    try {
        m_udpSocket = new QUdpSocket(this);

        if (m_broadcastCheck->isChecked()) {
            // 在Qt6中使用 MulticastLoopbackOption
            m_udpSocket->setSocketOption(QAbstractSocket::MulticastLoopbackOption, 1);
        }

        // 绑定本地地址
        if (!m_udpSocket->bind(QHostAddress(m_localIpEdit->text()), m_localPortSpin->value())) {
            throw std::runtime_error("绑定失败");
        }

        connect(m_udpSocket, &QUdpSocket::readyRead, this, &UDPAnalyzer::onReadyRead);

        m_isConnected = true;
        updateUIState();

        m_logTextEdit->append(QString("[%1] UDP连接成功: %2:%3 -> %4:%5")
                                  .arg(QDateTime::currentDateTime().toString("hh:mm:ss"))
                                  .arg(m_localIpEdit->text())
                                  .arg(m_localPortSpin->value())
                                  .arg(m_targetIpEdit->text())
                                  .arg(m_targetPortSpin->value()));

    } catch (const std::exception& e) {
        QMessageBox::critical(this, "连接错误", QString("无法建立UDP连接: %1").arg(e.what()));
        if (m_udpSocket) {
            m_udpSocket->deleteLater();
            m_udpSocket = nullptr;
        }
    }
}

void UDPAnalyzer::stopUDPConnection()
{
    if (m_udpSocket) {
        m_udpSocket->close();
        m_udpSocket->deleteLater();
        m_udpSocket = nullptr;
    }

    m_isConnected = false;
    updateUIState();

    m_logTextEdit->append(QString("[%1] UDP连接已关闭")
                              .arg(QDateTime::currentDateTime().toString("hh:mm:ss")));
}

void UDPAnalyzer::sendData(const QByteArray& data)
{
    if (!m_udpSocket || !m_isConnected) {
        QMessageBox::warning(this, "发送错误", "请先连接UDP");
        return;
    }

    qint64 bytesSent = m_udpSocket->writeDatagram(data,
                                                  QHostAddress(m_targetIpEdit->text()), m_targetPortSpin->value());

    if (bytesSent == -1) {
        m_errorCount++;
        m_logTextEdit->append(QString("[%1] 发送失败: %2")
                                  .arg(QDateTime::currentDateTime().toString("hh:mm:ss"))
                                  .arg(m_udpSocket->errorString()));
    } else {
        QString displayText;
        if (m_hexRadio->isChecked()) {
            displayText = data.toHex(' ').toUpper();
        } else {
            displayText = QString::fromUtf8(data);
        }

        m_logTextEdit->append(QString("[%1] 发送: %2")
                                  .arg(QDateTime::currentDateTime().toString("hh:mm:ss"))
                                  .arg(displayText));
    }

    if (m_autoScrollCheck->isChecked()) {
        QScrollBar *scrollbar = m_logTextEdit->verticalScrollBar();
        scrollbar->setValue(scrollbar->maximum());
    }
}

void UDPAnalyzer::onReadyRead()
{
    while (m_udpSocket && m_udpSocket->hasPendingDatagrams()) {
        QByteArray datagram;
        datagram.resize(m_udpSocket->pendingDatagramSize());

        QHostAddress sender;
        quint16 senderPort;
        m_udpSocket->readDatagram(datagram.data(), datagram.size(), &sender, &senderPort);

        m_receiveCount += datagram.size();

        QString displayText;
        // 这里可以根据显示模式选择十六进制或ASCII显示
        displayText = datagram.toHex(' ').toUpper();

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

QByteArray UDPAnalyzer::hexStringToBytes(const QString& hexString)
{
    QString cleaned = hexString;
    cleaned.remove(' ').remove('\n').remove('\r').remove('\t');

    if (cleaned.length() % 2 != 0) {
        cleaned = '0' + cleaned;
    }

    return QByteArray::fromHex(cleaned.toLatin1());
}

void UDPAnalyzer::updateUIState()
{
    if (m_isConnected) {
        m_connectBtn->setText("断开");
        m_sendBtn->setEnabled(true);
    } else {
        m_connectBtn->setText("连接");
        m_sendBtn->setEnabled(false);
    }
}
// 在文件末尾添加缺失的槽函数实现
void UDPAnalyzer::onClearClicked()
{
    m_logTextEdit->clear();
    QMessageBox::information(this, "清除", "日志已清除");
}

void UDPAnalyzer::onModeChanged()
{
    // 移除对 statusBar() 的调用
    // QString mode = m_hexRadio->isChecked() ? "十六进制" : "ASCII";
    // statusBar()->showMessage(QString("当前发送模式: %1").arg(mode), 2000);

    // 改为简单的控制台输出或更新UI
    QString mode = m_hexRadio->isChecked() ? "十六进制" : "ASCII";

    // 可以在日志中显示
    m_logTextEdit->append(QString("模式已切换为: %1").arg(mode));

    // 或者用QMessageBox提示
    // QMessageBox::information(this, "模式切换", QString("当前发送模式: %1").arg(mode));
}
