#ifndef UDPANALYZER_H
#define UDPANALYZER_H

#include <QWidget>
#include <QUdpSocket>
#include <QHostAddress>
#include <QByteArray>

class UDPAnalyzer : public QWidget
{
    Q_OBJECT

public:
    explicit UDPAnalyzer(QWidget *parent = nullptr);
    ~UDPAnalyzer();

signals:
    void dataReceived(const QByteArray& data);

public slots:
    void startUDPConnection();
    void stopUDPConnection();
    void sendData(const QByteArray& data);

private slots:
    void onReadyRead();
    void onConnectClicked();
    void onSendClicked();
    void onClearClicked();
    void onModeChanged();

private:
    void setupUI();
    void setupConnections();
    void updateUIState();
    QByteArray hexStringToBytes(const QString& hexString);

    // 控件指针
    class QLineEdit *m_localIpEdit;
    class QSpinBox *m_localPortSpin;
    class QLineEdit *m_targetIpEdit;
    class QSpinBox *m_targetPortSpin;
    class QCheckBox *m_broadcastCheck;
    class QRadioButton *m_hexRadio;
    class QRadioButton *m_asciiRadio;
    class QTextEdit *m_sendTextEdit;
    class QTextEdit *m_logTextEdit;
    class QPushButton *m_connectBtn;
    class QPushButton *m_sendBtn;
    class QPushButton *m_clearBtn;
    class QCheckBox *m_autoScrollCheck;

    // UDP相关
    QUdpSocket *m_udpSocket;
    bool m_isConnected;

    // 统计
    int m_receiveCount;
    int m_errorCount;
};

#endif // UDPANALYZER_H
