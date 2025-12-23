//串口通信，包括连接、数据发送和接收，双通道模拟信号分析等功能
//还未完成时域频域的信号波形分析（可以不完成）

#include "serialanalyzer.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QLabel>
#include <QPushButton>
#include <QComboBox>
#include <QTextEdit>
#include <QRadioButton>
#include <QButtonGroup>
#include <QCheckBox>
#include <QMessageBox>
#include <QDateTime>
#include <QScrollBar>
#include <QSerialPort>
#include <QSerialPortInfo>

SerialAnalyzer::SerialAnalyzer(QWidget *parent)
    : QWidget(parent)
    , m_serialPort(nullptr)
    , m_isConnected(false)
    , m_receiveCount(0)
    , m_errorCount(0)
{
    setupUI();
    setupConnections();
    refreshSerialPorts();
    updateUIState();
}

SerialAnalyzer::~SerialAnalyzer()
{
    if (m_serialPort && m_serialPort->isOpen()) {
        m_serialPort->close();
    }
    delete m_serialPort;
}

void SerialAnalyzer::setupUI()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);

    // 串口设置组
    QGroupBox *serialGroup = new QGroupBox("串口设置", this);
    QGridLayout *serialLayout = new QGridLayout(serialGroup);

    // 第一行：端口选择
    serialLayout->addWidget(new QLabel("端口:"), 0, 0);
    m_portCombo = new QComboBox(serialGroup);
    m_refreshBtn = new QPushButton("刷新", serialGroup);
    m_refreshBtn->setMaximumWidth(60);

    QHBoxLayout *portLayout = new QHBoxLayout();
    portLayout->addWidget(m_portCombo);
    portLayout->addWidget(m_refreshBtn);
    serialLayout->addLayout(portLayout, 0, 1, 1, 3);

    // 第二行：波特率和数据位
    serialLayout->addWidget(new QLabel("波特率:"), 1, 0);
    m_baudCombo = new QComboBox(serialGroup);
    m_baudCombo->addItems({"9600", "19200", "38400", "57600", "115200", "230400", "460800", "921600"});
    m_baudCombo->setCurrentText("115200");
    serialLayout->addWidget(m_baudCombo, 1, 1);

    serialLayout->addWidget(new QLabel("数据位:"), 1, 2);
    m_dataBitsCombo = new QComboBox(serialGroup);
    m_dataBitsCombo->addItems({"5", "6", "7", "8"});
    m_dataBitsCombo->setCurrentText("8");
    serialLayout->addWidget(m_dataBitsCombo, 1, 3);

    // 第三行：停止位和校验位
    serialLayout->addWidget(new QLabel("停止位:"), 2, 0);
    m_stopBitsCombo = new QComboBox(serialGroup);
    m_stopBitsCombo->addItems({"1", "1.5", "2"});
    m_stopBitsCombo->setCurrentText("1");
    serialLayout->addWidget(m_stopBitsCombo, 2, 1);

    serialLayout->addWidget(new QLabel("校验位:"), 2, 2);
    m_parityCombo = new QComboBox(serialGroup);
    m_parityCombo->addItems({"无", "奇校验", "偶校验", "标记", "空格"});
    m_parityCombo->setCurrentText("无");
    serialLayout->addWidget(m_parityCombo, 2, 3);

    // 第四行：流控制
    serialLayout->addWidget(new QLabel("流控制:"), 3, 0);
    m_flowControlCombo = new QComboBox(serialGroup);
    m_flowControlCombo->addItems({"无", "硬件", "软件"});
    m_flowControlCombo->setCurrentText("无");
    serialLayout->addWidget(m_flowControlCombo, 3, 1);

    serialGroup->setLayout(serialLayout);
    mainLayout->addWidget(serialGroup);

    // 发送设置组
    QGroupBox *sendGroup = new QGroupBox("数据发送", this);
    QVBoxLayout *sendLayout = new QVBoxLayout(sendGroup);

    // 发送格式选择
    QHBoxLayout *formatLayout = new QHBoxLayout();
    formatLayout->addWidget(new QLabel("发送格式:"));
    m_hexRadio = new QRadioButton("十六进制", sendGroup);
    m_asciiRadio = new QRadioButton("ASCII", sendGroup);
    m_hexRadio->setChecked(true);

    QButtonGroup *formatGroup = new QButtonGroup(this);
    formatGroup->addButton(m_hexRadio);
    formatGroup->addButton(m_asciiRadio);

    formatLayout->addWidget(m_hexRadio);
    formatLayout->addWidget(m_asciiRadio);
    formatLayout->addStretch();

    // 自动发送选项
    m_autoSendCheck = new QCheckBox("自动发送", sendGroup);
    m_autoSendInterval = new QSpinBox(sendGroup);
    m_autoSendInterval->setRange(100, 10000);
    m_autoSendInterval->setValue(1000);
    m_autoSendInterval->setSuffix(" ms");
    m_autoSendInterval->setEnabled(false);

    formatLayout->addWidget(m_autoSendCheck);
    formatLayout->addWidget(m_autoSendInterval);
    sendLayout->addLayout(formatLayout);

    // 发送数据输入
    sendLayout->addWidget(new QLabel("发送数据:"));
    m_sendTextEdit = new QTextEdit(sendGroup);
    m_sendTextEdit->setMaximumHeight(80);
    m_sendTextEdit->setPlaceholderText(
        "输入要通过串口发送的数据...\n"
        "十六进制格式示例: 01 02 AA FF\n"
        "ASCII格式示例: Hello World"
        );
    sendLayout->addWidget(m_sendTextEdit);

    // 发送按钮
    QHBoxLayout *sendBtnLayout = new QHBoxLayout();
    m_connectBtn = new QPushButton("打开串口", sendGroup);
    m_sendBtn = new QPushButton("发送", sendGroup);
    m_sendBtn->setEnabled(false);
    m_clearBtn = new QPushButton("清空", sendGroup);
    m_clearSendBtn = new QPushButton("清空发送", sendGroup);

    sendBtnLayout->addWidget(m_connectBtn);
    sendBtnLayout->addWidget(m_sendBtn);
    sendBtnLayout->addWidget(m_clearBtn);
    sendBtnLayout->addWidget(m_clearSendBtn);
    sendBtnLayout->addStretch();
    sendLayout->addLayout(sendBtnLayout);

    sendGroup->setLayout(sendLayout);
    mainLayout->addWidget(sendGroup);

    // 接收显示组
    QGroupBox *receiveGroup = new QGroupBox("数据接收", this);
    QVBoxLayout *receiveLayout = new QVBoxLayout(receiveGroup);

    // 显示选项
    QHBoxLayout *displayLayout = new QHBoxLayout();
    QLabel *displayLabel = new QLabel("显示格式:", receiveGroup);
    m_displayHexRadio = new QRadioButton("十六进制", receiveGroup);
    m_displayAsciiRadio = new QRadioButton("ASCII", receiveGroup);
    m_displayHexRadio->setChecked(true);

    m_autoScrollCheck = new QCheckBox("自动滚动", receiveGroup);
    m_autoScrollCheck->setChecked(true);
    m_clearOnConnectCheck = new QCheckBox("连接时清空", receiveGroup);
    m_clearOnConnectCheck->setChecked(true);

    displayLayout->addWidget(displayLabel);
    displayLayout->addWidget(m_displayHexRadio);
    displayLayout->addWidget(m_displayAsciiRadio);
    displayLayout->addStretch();
    displayLayout->addWidget(m_autoScrollCheck);
    displayLayout->addWidget(m_clearOnConnectCheck);
    receiveLayout->addLayout(displayLayout);

    // 接收显示区域
    m_logTextEdit = new QTextEdit(receiveGroup);
    m_logTextEdit->setMaximumHeight(200);
    m_logTextEdit->setReadOnly(true);
    receiveLayout->addWidget(m_logTextEdit);

    // 统计信息和清空按钮
    QHBoxLayout *statsLayout = new QHBoxLayout();
    m_receiveLabel = new QLabel("接收: 0 字节", receiveGroup);
    m_errorLabel = new QLabel("错误: 0", receiveGroup);
    m_clearReceiveBtn = new QPushButton("清空接收", receiveGroup);

    statsLayout->addWidget(m_receiveLabel);
    statsLayout->addStretch();
    statsLayout->addWidget(m_errorLabel);
    statsLayout->addWidget(m_clearReceiveBtn);
    receiveLayout->addLayout(statsLayout);

    receiveGroup->setLayout(receiveLayout);
    mainLayout->addWidget(receiveGroup);

    setLayout(mainLayout);
}

void SerialAnalyzer::setupConnections()
{
    connect(m_connectBtn, &QPushButton::clicked, this, &SerialAnalyzer::onConnectClicked);
    connect(m_sendBtn, &QPushButton::clicked, this, &SerialAnalyzer::onSendClicked);
    connect(m_clearBtn, &QPushButton::clicked, m_logTextEdit, &QTextEdit::clear);
    connect(m_clearSendBtn, &QPushButton::clicked, m_sendTextEdit, &QTextEdit::clear);
    connect(m_clearReceiveBtn, &QPushButton::clicked, this, &SerialAnalyzer::onClearReceiveClicked);
    connect(m_refreshBtn, &QPushButton::clicked, this, &SerialAnalyzer::refreshSerialPorts);
    connect(m_autoSendCheck, &QCheckBox::toggled, m_autoSendInterval, &QSpinBox::setEnabled);
}

void SerialAnalyzer::onConnectClicked()
{
    if (!m_isConnected) {
        openSerialPort();
    } else {
        closeSerialPort();
    }
}

void SerialAnalyzer::onSendClicked()
{
    QString text = m_sendTextEdit->toPlainText().trimmed();
    if (text.isEmpty()) {
        QMessageBox::warning(this, "发送错误", "请输入要发送的数据");
        return;
    }

    QByteArray data;
    if (m_hexRadio->isChecked()) {
        data = hexStringToBytes(text);
        if (data.isEmpty()) {
            QMessageBox::warning(this, "格式错误", "十六进制格式不正确");
            return;
        }
    } else {
        data = text.toUtf8();
    }

    if (!data.isEmpty()) {
        sendSerialData(data);
    }
}

void SerialAnalyzer::onClearReceiveClicked()
{
    m_logTextEdit->clear();
    m_receiveCount = 0;
    m_errorCount = 0;
    updateStatsDisplay();
}

void SerialAnalyzer::refreshSerialPorts()
{
    QString currentPort = m_portCombo->currentText();
    m_portCombo->clear();

    QList<QSerialPortInfo> ports = QSerialPortInfo::availablePorts();
    for (const QSerialPortInfo &port : ports) {
        QString portInfo = QString("%1 - %2").arg(port.portName()).arg(port.description());
        m_portCombo->addItem(portInfo, port.portName());
    }

    if (m_portCombo->count() == 0) {
        m_portCombo->addItem("未找到串口");
    }

    // 尝试恢复之前选择的端口
    int index = m_portCombo->findData(currentPort);
    if (index != -1) {
        m_portCombo->setCurrentIndex(index);
    }
}

void SerialAnalyzer::openSerialPort()
{
    if (m_serialPort) {
        closeSerialPort();
    }

    try {
        m_serialPort = new QSerialPort(this);

        // 设置串口参数
        QString portName = m_portCombo->currentData().toString();
        if (portName.isEmpty()) {
            portName = m_portCombo->currentText().split(" - ").first();
        }
        m_serialPort->setPortName(portName);

        m_serialPort->setBaudRate(m_baudCombo->currentText().toInt());

        // 数据位
        int dataBits = m_dataBitsCombo->currentText().toInt();
        m_serialPort->setDataBits(static_cast<QSerialPort::DataBits>(dataBits));

        // 停止位
        QString stopBits = m_stopBitsCombo->currentText();
        if (stopBits == "1") m_serialPort->setStopBits(QSerialPort::OneStop);
        else if (stopBits == "1.5") m_serialPort->setStopBits(QSerialPort::OneAndHalfStop);
        else if (stopBits == "2") m_serialPort->setStopBits(QSerialPort::TwoStop);

        // 校验位
        QString parity = m_parityCombo->currentText();
        if (parity == "无") m_serialPort->setParity(QSerialPort::NoParity);
        else if (parity == "奇校验") m_serialPort->setParity(QSerialPort::OddParity);
        else if (parity == "偶校验") m_serialPort->setParity(QSerialPort::EvenParity);
        else if (parity == "标记") m_serialPort->setParity(QSerialPort::MarkParity);
        else if (parity == "空格") m_serialPort->setParity(QSerialPort::SpaceParity);

        // 流控制
        QString flowControl = m_flowControlCombo->currentText();
        if (flowControl == "无") m_serialPort->setFlowControl(QSerialPort::NoFlowControl);
        else if (flowControl == "硬件") m_serialPort->setFlowControl(QSerialPort::HardwareControl);
        else if (flowControl == "软件") m_serialPort->setFlowControl(QSerialPort::SoftwareControl);

        if (!m_serialPort->open(QIODevice::ReadWrite)) {
            throw std::runtime_error(m_serialPort->errorString().toStdString());
        }

        connect(m_serialPort, &QSerialPort::readyRead, this, &SerialAnalyzer::onSerialReadyRead);
        connect(m_serialPort, &QSerialPort::errorOccurred, this, &SerialAnalyzer::onSerialError);

        m_isConnected = true;
        updateUIState();

        if (m_clearOnConnectCheck->isChecked()) {
            m_logTextEdit->clear();
        }

        m_logTextEdit->append(QString("[%1] 串口打开成功: %2, %3 bps, %4%5%6")
                                  .arg(QDateTime::currentDateTime().toString("hh:mm:ss"))
                                  .arg(portName)
                                  .arg(m_baudCombo->currentText())
                                  .arg(m_dataBitsCombo->currentText())
                                  .arg(m_parityCombo->currentText().left(1))
                                  .arg(m_stopBitsCombo->currentText()));

    } catch (const std::exception& e) {
        QMessageBox::critical(this, "串口错误", QString("无法打开串口: %1").arg(e.what()));
        if (m_serialPort) {
            m_serialPort->deleteLater();
            m_serialPort = nullptr;
        }
    }
}

void SerialAnalyzer::closeSerialPort()
{
    if (m_serialPort) {
        if (m_serialPort->isOpen()) {
            m_serialPort->close();
        }
        m_serialPort->deleteLater();
        m_serialPort = nullptr;
    }

    m_isConnected = false;
    updateUIState();

    m_logTextEdit->append(QString("[%1] 串口已关闭")
                              .arg(QDateTime::currentDateTime().toString("hh:mm:ss")));
}

void SerialAnalyzer::sendSerialData(const QByteArray& data)
{
    if (!m_serialPort || !m_serialPort->isOpen()) {
        QMessageBox::warning(this, "发送错误", "请先打开串口");
        return;
    }

    qint64 bytesWritten = m_serialPort->write(data);
    if (bytesWritten == -1) {
        m_errorCount++;
        updateStatsDisplay();

        m_logTextEdit->append(QString("[%1] 发送失败: %2")
                                  .arg(QDateTime::currentDateTime().toString("hh:mm:ss"))
                                  .arg(m_serialPort->errorString()));
    } else {
        QString displayText;
        if (m_hexRadio->isChecked()) {
            displayText = data.toHex(' ').toUpper();
        } else {
            displayText = QString::fromUtf8(data);
            // 转义不可见字符
            displayText = displayText.toHtmlEscaped();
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

void SerialAnalyzer::onSerialReadyRead()
{
    if (!m_serialPort) return;

    QByteArray data = m_serialPort->readAll();
    if (data.isEmpty()) return;

    m_receiveCount += data.size();
    updateStatsDisplay();

    QString displayText;
    if (m_displayHexRadio->isChecked()) {
        // 十六进制显示，每行显示16个字节
        for (int i = 0; i < data.size(); ++i) {
            if (i > 0 && i % 16 == 0) displayText += "\n";
            displayText += QString("%1 ").arg(static_cast<quint8>(data[i]), 2, 16, QChar('0')).toUpper();
        }
    } else {
        // ASCII显示，转义不可见字符
        displayText = QString::fromUtf8(data).toHtmlEscaped();
        // 将换行符转换为可见形式
        displayText.replace("\n", "\\n").replace("\r", "\\r").replace("\t", "\\t");
    }

    m_logTextEdit->append(QString("[%1] 接收: %2")
                              .arg(QDateTime::currentDateTime().toString("hh:mm:ss"))
                              .arg(displayText));

    emit dataReceived(data);

    if (m_autoScrollCheck->isChecked()) {
        QScrollBar *scrollbar = m_logTextEdit->verticalScrollBar();
        scrollbar->setValue(scrollbar->maximum());
    }
}

void SerialAnalyzer::onSerialError(QSerialPort::SerialPortError error)
{
    if (error != QSerialPort::NoError) {
        m_errorCount++;
        updateStatsDisplay();

        m_logTextEdit->append(QString("[%1] 串口错误: %2")
                                  .arg(QDateTime::currentDateTime().toString("hh:mm:ss"))
                                  .arg(m_serialPort->errorString()));

        if (error == QSerialPort::ResourceError) {
            closeSerialPort();
        }
    }
}

QByteArray SerialAnalyzer::hexStringToBytes(const QString& hexString)
{
    QString cleaned = hexString;
    // 移除所有空白字符
    cleaned.remove(QRegularExpression("[\\s\\n\\r\\t]"));

    if (cleaned.length() % 2 != 0) {
        return QByteArray(); // 无效的十六进制字符串
    }

    return QByteArray::fromHex(cleaned.toLatin1());
}

void SerialAnalyzer::updateUIState()
{
    if (m_isConnected) {
        m_connectBtn->setText("关闭串口");
        m_sendBtn->setEnabled(true);
        m_portCombo->setEnabled(false);
        m_baudCombo->setEnabled(false);
        m_dataBitsCombo->setEnabled(false);
        m_stopBitsCombo->setEnabled(false);
        m_parityCombo->setEnabled(false);
        m_flowControlCombo->setEnabled(false);
    } else {
        m_connectBtn->setText("打开串口");
        m_sendBtn->setEnabled(false);
        m_portCombo->setEnabled(true);
        m_baudCombo->setEnabled(true);
        m_dataBitsCombo->setEnabled(true);
        m_stopBitsCombo->setEnabled(true);
        m_parityCombo->setEnabled(true);
        m_flowControlCombo->setEnabled(true);
    }
}

void SerialAnalyzer::updateStatsDisplay()
{
    m_receiveLabel->setText(QString("接收: %1 字节").arg(m_receiveCount));
    m_errorLabel->setText(QString("错误: %1").arg(m_errorCount));
}
