#include "waveformdrawer.h"

// 必须包含的头文件
#include <QPainter>        // 🔴 关键：添加这行
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QLabel>
#include <QPushButton>
#include <QRadioButton>
#include <QComboBox>
#include <QLineEdit>
#include <QButtonGroup>
#include <QIntValidator>
#include <QMessageBox>
#include <cmath>

// SimpleCanvas实现（保持不变）
class SimpleCanvas : public QWidget
{
public:
    SimpleCanvas(QWidget *parent = nullptr) : QWidget(parent) {
        setMinimumSize(400, 300);
        setStyleSheet("background-color: white; border: 1px solid gray;");
    }

protected:
    void paintEvent(QPaintEvent *event) override;
};

void SimpleCanvas::paintEvent(QPaintEvent *event)
{
    QPainter painter(this);  // 🔴 现在QPainter是完整类型
    painter.setRenderHint(QPainter::Antialiasing);

    // 绘制网格
    painter.setPen(QPen(Qt::lightGray, 1, Qt::DotLine));
    for (int x = 0; x < width(); x += 20) {
        painter.drawLine(x, 0, x, height());
    }
    for (int y = 0; y < height(); y += 20) {
        painter.drawLine(0, y, width(), y);
    }

    // 绘制提示文字
    painter.setPen(Qt::black);
    painter.drawText(rect(), Qt::AlignCenter, "波形绘制区域\n点击生成曲线查看效果");
}

// WaveformDrawer实现（保持不变）
WaveformDrawer::WaveformDrawer(QWidget *parent)
    : QWidget(parent)
    , m_canvasLabel(nullptr)  // 🔴 现在类型匹配
    , m_modeSmooth(nullptr)
    , m_modePolyline(nullptr)
    , m_pointCountCombo(nullptr)
    , m_bitLengthEdit(nullptr)
    , m_generateBtn(nullptr)
    , m_clearBtn(nullptr)
    , m_saveBtn(nullptr)
    , m_modeGroup(nullptr)
    , m_isSmoothMode(true)
{
    setupUI();
    setupConnections();
}
WaveformDrawer::~WaveformDrawer()
{
    // 不需要删除子控件，Qt的父子关系会自动处理
}

void WaveformDrawer::setupUI()
{
    // 主布局
    QVBoxLayout *mainLayout = new QVBoxLayout(this);

    // 参数设置区域
    QGroupBox *paramGroup = new QGroupBox("参数设置", this);
    QGridLayout *paramLayout = new QGridLayout(paramGroup);

    // 曲线模式选择
    m_modeSmooth = new QRadioButton("平滑曲线模式", paramGroup);
    m_modePolyline = new QRadioButton("折线模式", paramGroup);
    m_modeSmooth->setChecked(true);

    m_modeGroup = new QButtonGroup(this);
    m_modeGroup->addButton(m_modeSmooth);
    m_modeGroup->addButton(m_modePolyline);

    paramLayout->addWidget(new QLabel("曲线模式:"), 0, 0);
    QHBoxLayout *modeLayout = new QHBoxLayout();
    modeLayout->addWidget(m_modeSmooth);
    modeLayout->addWidget(m_modePolyline);
    paramLayout->addLayout(modeLayout, 0, 1);

    // 数据点数选择
    m_pointCountCombo = new QComboBox(paramGroup);
    QStringList pointCounts = {"32", "64", "128", "256", "512", "1024", "2048", "4096", "8192"};
    m_pointCountCombo->addItems(pointCounts);
    m_pointCountCombo->setCurrentText("256");

    paramLayout->addWidget(new QLabel("生成数据点数:"), 1, 0);
    paramLayout->addWidget(m_pointCountCombo, 1, 1);

    // 数据宽度输入
    m_bitLengthEdit = new QLineEdit(paramGroup);
    m_bitLengthEdit->setText("16");
    m_bitLengthEdit->setValidator(new QIntValidator(4, 32, this));

    paramLayout->addWidget(new QLabel("数据宽度(位):"), 2, 0);
    paramLayout->addWidget(m_bitLengthEdit, 2, 1);

    paramGroup->setLayout(paramLayout);
    mainLayout->addWidget(paramGroup);

    // 画布区域
    m_canvasLabel = new SimpleCanvas(this);
    mainLayout->addWidget(m_canvasLabel);

    // 按钮布局
    QHBoxLayout *btnLayout1 = new QHBoxLayout();
    m_generateBtn = new QPushButton("生成曲线", this);
    m_clearBtn = new QPushButton("清除", this);

    btnLayout1->addWidget(m_generateBtn);
    btnLayout1->addWidget(m_clearBtn);
    mainLayout->addLayout(btnLayout1);

    QHBoxLayout *btnLayout2 = new QHBoxLayout();
    m_saveBtn = new QPushButton("保存到文件", this);
    btnLayout2->addWidget(m_saveBtn);
    mainLayout->addLayout(btnLayout2);

    setLayout(mainLayout);
}

void WaveformDrawer::setupConnections()
{
    connect(m_modeSmooth, &QRadioButton::toggled, this, &WaveformDrawer::onModeChanged);
    connect(m_modePolyline, &QRadioButton::toggled, this, &WaveformDrawer::onModeChanged);
    connect(m_generateBtn, &QPushButton::clicked, this, &WaveformDrawer::onGenerateClicked);
    connect(m_clearBtn, &QPushButton::clicked, this, &WaveformDrawer::onClearClicked);
    connect(m_saveBtn, &QPushButton::clicked, this, &WaveformDrawer::onSaveClicked);
}

void WaveformDrawer::onModeChanged()
{
    m_isSmoothMode = m_modeSmooth->isChecked();
    QString mode = m_isSmoothMode ? "平滑曲线" : "折线";
    m_canvasLabel->setToolTip(QString("当前模式: %1").arg(mode));
}

void WaveformDrawer::onGenerateClicked()
{
    // 生成测试数据（正弦波）
    QVector<int> testData;
    int numPoints = m_pointCountCombo->currentText().toInt();
    int bitWidth = m_bitLengthEdit->text().toInt();

    int maxValue = (1 << bitWidth) - 1;  // 2^bitWidth - 1

    for (int i = 0; i < numPoints; ++i) {
        double x = 2 * M_PI * i / numPoints;
        // 生成正弦波，范围在 0 到 maxValue 之间
        int value = static_cast<int>((std::sin(x) + 1) * 0.5 * maxValue);
        testData.append(value);
    }

    // 更新画布显示
    m_canvasLabel->update();  // 触发重绘

    // 发射信号
    emit dataGenerated(testData, bitWidth);

    QString mode = m_isSmoothMode ? "平滑曲线" : "折线";
    QMessageBox::information(this, "生成成功",
                             QString("已生成 %1 个点的%2数据\n位宽: %3位").arg(numPoints).arg(mode).arg(bitWidth));
}

void WaveformDrawer::onClearClicked()
{
    m_canvasLabel->update();  // 清除画布
    QMessageBox::information(this, "清除", "画布已清除");
}

void WaveformDrawer::onSaveClicked()
{
    // 模拟保存功能
    QString mode = m_isSmoothMode ? "平滑曲线" : "折线";
    int numPoints = m_pointCountCombo->currentText().toInt();
    int bitWidth = m_bitLengthEdit->text().toInt();

    QMessageBox::information(this, "保存",
                             QString("已保存 %1 个点的%2数据\n位宽: %3位").arg(numPoints).arg(mode).arg(bitWidth));
}
