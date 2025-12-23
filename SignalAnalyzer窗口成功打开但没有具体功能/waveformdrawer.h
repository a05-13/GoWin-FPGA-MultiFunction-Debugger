#ifndef WAVEFORMDRAWER_H
#define WAVEFORMDRAWER_H

#include <QWidget>
#include <QVector>

// 前向声明
class SimpleCanvas;  // 添加这个前向声明

class WaveformDrawer : public QWidget
{
    Q_OBJECT

public:
    explicit WaveformDrawer(QWidget *parent = nullptr);
    ~WaveformDrawer();

signals:
    void dataGenerated(const QVector<int>& data, int bitWidth);

private slots:
    void onModeChanged();
    void onGenerateClicked();
    void onClearClicked();
    void onSaveClicked();

private:
    void setupUI();
    void setupConnections();

    // 🔴 关键修改：将QLabel*改为SimpleCanvas*
    SimpleCanvas *m_canvasLabel;  // 原来是QLabel*

    // 其他控件指针
    class QRadioButton *m_modeSmooth;
    class QRadioButton *m_modePolyline;
    class QComboBox *m_pointCountCombo;
    class QLineEdit *m_bitLengthEdit;
    class QPushButton *m_generateBtn;
    class QPushButton *m_clearBtn;
    class QPushButton *m_saveBtn;
    class QButtonGroup *m_modeGroup;

    bool m_isSmoothMode;
};

#endif // WAVEFORMDRAWER_H
