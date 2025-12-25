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
        if (!m_previewData.isEmpty()) {
            canvasPainter.setPen(QPen(QColor(0, 120, 215), 2));

            int width = pixmap.width();
            int height = pixmap.height();

            // 找到数据范围
            int minVal = *std::min_element(m_previewData.begin(), m_previewData.end());
            int maxVal = *std::max_element(m_previewData.begin(), m_previewData.end());
            if (maxVal == minVal) maxVal = minVal + 1;

            // 绘制波形线
            double xStep = static_cast<double>(width) / (m_previewData.size() - 1);
            QPainterPath path;

            for (int i = 0; i < m_previewData.size(); ++i) {
                double x = i * xStep;
                double y = height - ((m_previewData[i] - minVal) / static_cast<double>(maxVal - minVal)) * height;

                if (i == 0) {
                    path.moveTo(x, y);
                } else {
                    path.lineTo(x, y);
                }
            }

            canvasPainter.drawPath(path);
        }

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

void WaveformPreviewTooltip::loadPreviewData(int recordId)
{
    DBManager *dbManager = DBManager::instance();
    if (!dbManager) {
        setRecordInfo("数据库错误", 0, 0, "");
        return;
    }

    // 获取波形记录
    QJsonObject record = dbManager->getWaveformRecordById(recordId);
    if (record.isEmpty()) {
        setRecordInfo("记录不存在", 0, 0, "");
        return;
    }


    QString name = record["name"].toString();
    int pointCount = record["point_count"].toInt();
    int bitWidth = record["bit_width"].toInt();
    QString mode = record["curve_mode"].toString() == "smooth" ? "平滑" : "折线";

    setRecordInfo(name, pointCount, bitWidth, mode);
    m_titleLabel->setText(QString("波形预览 - %1").arg(name));

    // 这里应该从数据库或文件加载实际数据
    // 为演示目的，生成模拟数据
    QVector<int> previewData;
    int maxPoints = 100; // 预览最大点数

    // 生成正弦波作为预览数据
    for (int i = 0; i < maxPoints; ++i) {
        double value = sin(i * 2 * M_PI / maxPoints) * 1000 + 1000;
        previewData.append(static_cast<int>(value));
    }

    setPreviewData(previewData, QString("波形预览 - %1").arg(name));
}

QVector<int> WaveformPreviewTooltip::generatePreviewWaveform(const QVector<int> &fullData, int maxPoints)
{
    if (fullData.size() <= maxPoints) {
        return fullData;
    }

    QVector<int> previewData;
    int step = fullData.size() / maxPoints;

    for (int i = 0; i < fullData.size(); i += step) {
        if (previewData.size() >= maxPoints) break;
        previewData.append(fullData[i]);
    }

    return previewData;
}
