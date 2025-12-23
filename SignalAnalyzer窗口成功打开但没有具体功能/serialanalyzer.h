#ifndef SERIALANALYZER_H
#define SERIALANALYZER_H

#include <QWidget>
#include <QSerialPort>
#include <QSerialPortInfo>
#include <QByteArray>

// 包含所有需要的控件头文件
#include <QComboBox>
#include <QSpinBox>         // ?? 关键：添加这行
#include <QTextEdit>
#include <QRadioButton>
#include <QCheckBox>
#include <QLabel>
#include <QPushButton>

class SerialAnalyzer : public QWidget
{
    Q_OBJECT

public:
    explicit SerialAnalyzer(QWidget *parent = nullptr);
    ~SerialAnalyzer();

signals:
    void dataReceived(const QByteArray& data);

private slots:
    void onSerialReadyRead();
    void onSerialError(QSerialPort::SerialPortError error);
    void onConnectClicked();
    void onSendClicked();
    void onClearReceiveClicked();
    void refreshSerialPorts();

private:
    void setupUI();
    void setupConnections();
    void updateUIState();
    void updateStatsDisplay();
    QByteArray hexStringToBytes(const QString& hexString);
    void openSerialPort();
    void closeSerialPort();
    void sendSerialData(const QByteArray& data);

    // 控件指针 - 现在使用完整类型
    QComboBox *m_portCombo;
    QComboBox *m_baudCombo;
    QComboBox *m_dataBitsCombo;
    QComboBox *m_stopBitsCombo;
    QComboBox *m_parityCombo;
    QComboBox *m_flowControlCombo;
    QRadioButton *m_hexRadio;
    QRadioButton *m_asciiRadio;
    QRadioButton *m_displayHexRadio;
    QRadioButton *m_displayAsciiRadio;
    QTextEdit *m_sendTextEdit;
    QTextEdit *m_logTextEdit;
    QPushButton *m_connectBtn;
    QPushButton *m_sendBtn;
    QPushButton *m_clearBtn;
    QPushButton *m_clearSendBtn;
    QPushButton *m_clearReceiveBtn;
    QPushButton *m_refreshBtn;
    QCheckBox *m_autoScrollCheck;
    QCheckBox *m_clearOnConnectCheck;
    QCheckBox *m_autoSendCheck;
    QSpinBox *m_autoSendInterval;
    QLabel *m_receiveLabel;
    QLabel *m_errorLabel;

    // 串口相关
    QSerialPort *m_serialPort;
    bool m_isConnected;

    // 统计
    int m_receiveCount;
    int m_errorCount;
};

#endif // SERIALANALYZER_H
