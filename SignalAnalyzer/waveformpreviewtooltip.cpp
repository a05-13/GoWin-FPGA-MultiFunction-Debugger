// waveformpreviewtooltip.cpp
#include "waveformpreviewtooltip.h"
#include "dbmanager.h"
#include <QPainterPath>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QTimer>
#include <QApplication>
#include <QScreen>
#include <QDebug>
#include <QFile>
#include <QTextStream>
#include <QDebug>
#include <QJsonObject>
#include <QJsonValue>



WaveformPreviewTooltip::WaveformPreviewTooltip(QWidget *parent)
    : QWidget(parent)
    , m_titleLabel(nullptr)
    , m_previewCanvas(nullptr)
    , m_infoLabel(nullptr)
    , m_hideTimer(nullptr)
    , m_recordId(-1)
    , m_pointCount(0)
    , m_bitWidth(0)
{
    setupUI();

    // 设置窗口属性
    setWindowFlags(Qt::ToolTip | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint);
    setAttribute(Qt::WA_TranslucentBackground);
    setAttribute(Qt::WA_ShowWithoutActivating);

    // 设置样式
    setStyleSheet("background-color: rgba(255, 255, 255, 245);"
                  "border: 1px solid #cccccc;"
                  "border-radius: 6px;"
                  "padding: 8px;");

    // 隐藏定时器
    m_hideTimer = new QTimer(this);
    m_hideTimer->setSingleShot(true);
    connect(m_hideTimer, &QTimer::timeout, this, &WaveformPreviewTooltip::hide);
}

WaveformPreviewTooltip::~WaveformPreviewTooltip()
{
}

void WaveformPreviewTooltip::setupUI()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(6);
    mainLayout->setContentsMargins(8, 8, 8, 8);

    // 标题标签
    m_titleLabel = new QLabel("波形预览", this);
    m_titleLabel->setStyleSheet("font-weight: bold; font-size: 12px; color: #333333;");
    mainLayout->addWidget(m_titleLabel);

    // 预览画布
    m_previewCanvas = new QWidget(this);
    m_previewCanvas->setMinimumSize(250, 120);
    m_previewCanvas->setStyleSheet("background-color: white; border: 1px solid #e0e0e0; border-radius: 3px;");
    mainLayout->addWidget(m_previewCanvas);

    // 信息标签
    m_infoLabel = new QLabel("", this);
    m_infoLabel->setStyleSheet("font-size: 10px; color: #666666;");
    m_infoLabel->setAlignment(Qt::AlignCenter);
    mainLayout->addWidget(m_infoLabel);

    setLayout(mainLayout);
}

void WaveformPreviewTooltip::setPreviewData(const QVector<int> &data, const QString &title)
{
    m_previewData = data;
    if (!title.isEmpty()) {
        m_titleLabel->setText(title);
    }
    update();
}

void WaveformPreviewTooltip::setRecordInfo(const QString &name, int pointCount, int bitWidth, const QString &mode)
{
    m_waveformName = name;
    m_pointCount = pointCount;
    m_bitWidth = bitWidth;
    m_curveMode = mode;

    m_infoLabel->setText(QString("名称: %1 | 点数: %2 | 位宽: %3位 | 模式: %4")
                             .arg(name).arg(pointCount).arg(bitWidth).arg(mode));
}

void WaveformPreviewTooltip::showTooltip(const QPoint &globalPos, int recordId)
{
    m_recordId = recordId;
    m_hideTimer->stop();

    // 加载预览数据
    loadPreviewData(recordId);

    // 调整位置避免超出屏幕
    QPoint adjustedPos = globalPos + QPoint(10, 10);
    QScreen *screen = QApplication::screenAt(globalPos);
    if (screen) {
        QRect screenGeometry = screen->availableGeometry();
        if (adjustedPos.x() + width() > screenGeometry.right()) {
            adjustedPos.setX(globalPos.x() - width() - 10);
        }
        if (adjustedPos.y() + height() > screenGeometry.bottom()) {
            adjustedPos.setY(globalPos.y() - height() - 10);
        }
    }

    move(adjustedPos);
    show();
}

void WaveformPreviewTooltip::hideTooltip()
{
    m_hideTimer->start(300); // 300ms后隐藏，避免闪烁
}

// waveformpreviewtooltip.cpp
void WaveformPreviewTooltip::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    // 绘制背景
    painter.setBrush(QColor(255, 255, 255, 245));
    painter.setPen(QPen(QColor(204, 204, 204), 1));
    painter.drawRoundedRect(rect().adjusted(0, 0, -1, -1), 6, 6);

    // 绘制波形预览
    if (!m_previewData.isEmpty() && m_previewCanvas) {
        QPixmap pixmap(m_previewCanvas->size());
        pixmap.fill(Qt::white);

        QPainter canvasPainter(&pixmap);
        canvasPainter.setRenderHint(QPainter::Antialiasing);

        // 绘制网格
        canvasPainter.setPen(QPen(QColor(240, 240, 240), 1));
        for (int x = 0; x < pixmap.width(); x += 20) {
            canvasPainter.drawLine(x, 0, x, pixmap.height());
        }
        for (int y = 0; y < pixmap.height(); y += 20) {
            canvasPainter.drawLine(0, y, pixmap.width(), y);
        }

        // 绘制波形
        canvasPainter.setPen(QPen(QColor(0, 120, 215), 2));

        int width = pixmap.width();
        int height = pixmap.height();

        // 找到数据范围
        int minVal = *std::min_element(m_previewData.begin(), m_previewData.end());
        int maxVal = *std::max_element(m_previewData.begin(), m_previewData.end());
        if (maxVal == minVal) maxVal = minVal + 1;

        // 🔴 关键修复：添加垂直边距
        double verticalMarginRatio = 0.1;  // 10%的垂直边距
        double verticalEffectiveHeight = height * (1.0 - 2 * verticalMarginRatio);
        double verticalTopMargin = height * verticalMarginRatio;

        // 🔴 关键修复：添加水平边距（可选）
        double horizontalMarginRatio = 0.05;  // 5%的水平边距
        double horizontalEffectiveWidth = width * (1.0 - 2 * horizontalMarginRatio);
        double horizontalLeftMargin = width * horizontalMarginRatio;
        double xStep = horizontalEffectiveWidth / (m_previewData.size() - 1);

        QPainterPath path;

        for (int i = 0; i < m_previewData.size(); ++i) {
            // 计算X坐标（添加水平边距）
            double x = horizontalLeftMargin + i * xStep;

            // 🔴 修复Y坐标计算：添加垂直边距
            double normalizedY = (m_previewData[i] - minVal) / static_cast<double>(maxVal - minVal);
            double y = height - (normalizedY * verticalEffectiveHeight + verticalTopMargin);

            if (i == 0) {
                path.moveTo(x, y);
            } else {
                path.lineTo(x, y);
            }


        }

        canvasPainter.drawPath(path);

        // 显示到画布
        QLabel *canvasLabel = m_previewCanvas->findChild<QLabel*>("canvasLabel");
        if (!canvasLabel) {
            canvasLabel = new QLabel(m_previewCanvas);
            canvasLabel->setObjectName("canvasLabel");
            canvasLabel->setScaledContents(true);
            QVBoxLayout *layout = new QVBoxLayout(m_previewCanvas);
            layout->setContentsMargins(0, 0, 0, 0);
            layout->addWidget(canvasLabel);
            m_previewCanvas->setLayout(layout);
        }
        canvasLabel->setPixmap(pixmap);
    }
}

// waveformpreviewtooltip.cpp
// waveformpreviewtooltip.cpp 中的 loadPreviewData 函数
void WaveformPreviewTooltip::loadPreviewData(int recordId)
{
    DBManager *dbManager = DBManager::instance();
    if (!dbManager) {
        setRecordInfo("数据库错误", 0, 0, "");
        return;
    }

    // 🔴 修复：正确调用函数，返回 QJsonObject
    QJsonObject record = dbManager->getWaveformRecordById(recordId);

    if (record.isEmpty()) {
        setRecordInfo("记录不存在", 0, 0, "");
        return;
    }
    // 打印所有字段
    qDebug() << "=== 数据库记录内容 ===";
    for (auto it = record.begin(); it != record.end(); ++it) {
        qDebug() << it.key() << ":" << it.value();
    }
    qDebug() << "=====================";
    // 从 QJsonObject 中获取数据
    QString name = record.value("name").toString();
    QString pointCountStr = record.value("point_count").toString();
    int pointCount=pointCountStr.toInt();
    QString bitWidthStr = record.value("bit_width").toString();
    int bitWidth=bitWidthStr.toInt();
    QString modeStr = record.value("curve_mode").toString("smooth");
    QString filePath = record.value("file_path").toString();

    QString mode = (modeStr == "smooth") ? "平滑" : "折线";

    qDebug() << "加载波形数据 - 名称:" << name
             << "点数:" << pointCount
             << "文件路径:" << filePath;

    setRecordInfo(name, pointCount, bitWidth, mode);
    m_titleLabel->setText(QString("波形预览 - %1").arg(name));

    // 从文件读取波形数据
    QVector<int> previewData = loadWaveformDataFromFile(filePath, qMin(10000, pointCount));

    if (previewData.isEmpty()) {
        qDebug() << "从文件读取数据失败，使用模拟数据:" << filePath;
        // 生成模拟预览数据
        for (int i = 0; i < qMin(100, pointCount); ++i) {
            double value = sin(i * 2 * M_PI / 100.0) * 1000 + 1000;
            previewData.append(static_cast<int>(value));
        }
    }

    setPreviewData(previewData);
}

QVector<int> WaveformPreviewTooltip::loadWaveformDataFromFile(const QString& filePath, int maxPoints)
{
    QVector<int> data;

    if (filePath.isEmpty()) {
        qDebug() << "文件路径为空";
        return data;
    }

    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qDebug() << "无法打开文件:" << filePath << "错误:" << file.errorString();
        return data;
    }

    QTextStream in(&file);
    QString content = in.readAll();
    file.close();

    // 处理逗号分隔的数据格式
    QStringList numberStrings = content.split(',', Qt::SkipEmptyParts);

    for (int i = 0; i < qMin(numberStrings.size(), maxPoints); ++i) {
        bool ok = false;
        int value = numberStrings[i].trimmed().toInt(&ok);
        if (ok) {
            data.append(value);
        }
    }

    qDebug() << "从" << filePath << "加载了" << data.size() << "个数据点";
    return data;
}


QVector<int> WaveformPreviewTooltip::generatePreviewWaveform(const QVector<int>& fullData, int maxPoints)
{
    if (fullData.size() <= maxPoints) {
        return fullData;
    }

    QVector<int> previewData;
    double step = static_cast<double>(fullData.size()) / maxPoints;

    for (int i = 0; i < maxPoints; ++i) {
        int index = static_cast<int>(i * step);
        if (index < fullData.size()) {
            previewData.append(fullData[index]);
        }
    }

    return previewData;
}
