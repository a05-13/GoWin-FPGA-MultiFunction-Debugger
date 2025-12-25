//波形绘制
//完成平滑曲线（三次样条插值）和折线（线性插值）

#include "waveformdrawer.h"

// 必须包含的头文件
#include <QPainter>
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
#include <QDebug>
#include <cmath>
#include <QMouseEvent>
#include <QInputDialog>
#include <QJsonObject>
#include <QJsonValue>
#include <QDateTime>
#include <QFileDialog>
#include <QFile>
#include <QTextStream>
#include <QDir>
#include <QFileInfo>
#include <QRegularExpression>
#include "dbmanager.h"

// =============================================
// SimpleCanvas 类的完整定义
// =============================================
// 🔴 注意：不要在.cpp文件中使用Q_OBJECT宏
// 我们将SimpleCanvas定义为普通类，不使用信号槽
class SimpleCanvas : public QWidget
{
public:
    enum CurveMode {
        Smooth,     // 平滑曲线模式
        Polyline
    };

    explicit SimpleCanvas(QWidget *parent = nullptr) : QWidget(parent) {
        setMinimumSize(400, 300);
        setStyleSheet("background-color: white; border: 1px solid gray;");
        m_controlPoints.clear();
        m_generatedPoints.clear();
        m_smoothPreviewPoints.clear();
        m_mode = Smooth;
        m_maxX = -1;
        m_showSmoothPreview = true;
    }

    void setMode(CurveMode mode) {
        m_mode = mode;
        if (mode == Smooth && m_controlPoints.size() >= 2) {
            updateSmoothPreview();
        }
        update();
    }

    void clearCanvas() {
        m_controlPoints.clear();
        m_generatedPoints.clear();
        m_smoothPreviewPoints.clear();
        m_maxX = -1;
        update();
    }

    int getControlPointsCount() const {
        return m_controlPoints.size();
    }

    QVector<QPoint> generateCurvePoints(int numPoints) {
        if (m_controlPoints.size() < 2) {
            return QVector<QPoint>();
        }

        if (m_mode == Polyline) {
            return generatePolylinePoints(numPoints);
        } else {
            return generateSmoothPoints(numPoints);
        }
    }

    QVector<int> getNormalizedData(int bitLength) {
        if (m_generatedPoints.isEmpty()) {
            return QVector<int>();
        }

        // 计算Y坐标的最大最小值和中点
        int minVal = INT_MAX;
        int maxVal = INT_MIN;
        for (const auto& point : m_generatedPoints) {
            minVal = qMin(minVal, point.y());
            maxVal = qMax(maxVal, point.y());
        }

        double midVal = (minVal + maxVal) / 2.0;
        int maxBitValue = (1 << bitLength) - 1;
        double valueRange = maxVal - minVal;

        QVector<int> normalizedData;
        for (const auto& point : m_generatedPoints) {
            double flippedY = 2 * midVal - point.y();

            int normalized = 0;
            if (valueRange != 0) {
                normalized = static_cast<int>(((flippedY - minVal) / valueRange) * maxBitValue);
            }

            normalized = qMax(0, qMin(normalized, maxBitValue));
            normalizedData.append(normalized);
        }

        return normalizedData;
    }

protected:
    void paintEvent(QPaintEvent *event) override {
        Q_UNUSED(event);

        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);

        // 绘制网格
        painter.setPen(QPen(QColor(240, 240, 240), 1));
        for (int x = 0; x < width(); x += 20) {
            painter.drawLine(x, 0, x, height());
        }
        for (int y = 0; y < height(); y += 20) {
            painter.drawLine(0, y, width(), y);
        }

        // 绘制坐标轴
        painter.setPen(QPen(QColor(200, 200, 200), 2));
        painter.drawLine(0, height()/2, width(), height()/2);
        painter.drawLine(width()/2, 0, width()/2, height());

        // 绘制平滑预览曲线
        if (m_mode == Smooth && m_showSmoothPreview && m_smoothPreviewPoints.size() >= 2) {
            painter.setPen(QPen(QColor(0, 120, 215), 3));
            painter.setBrush(Qt::NoBrush);

            for (int i = 1; i < m_smoothPreviewPoints.size(); ++i) {
                painter.drawLine(m_smoothPreviewPoints[i-1], m_smoothPreviewPoints[i]);
            }

            // 起点和终点标记
            painter.setBrush(QBrush(QColor(0, 120, 215, 100)));
            painter.setPen(QPen(QColor(0, 120, 215), 1));
            if (!m_smoothPreviewPoints.isEmpty()) {
                painter.drawEllipse(m_smoothPreviewPoints.first(), 4, 4);
                painter.drawEllipse(m_smoothPreviewPoints.last(), 4, 4);
            }
        }

        // 绘制控制点连接线
        if (m_controlPoints.size() > 1) {
            if (m_mode == Polyline) {
                painter.setPen(QPen(QColor(100, 100, 100), 2, Qt::SolidLine));
            } else {
                painter.setPen(QPen(QColor(150, 150, 150), 1, Qt::DashLine));
            }

            for (int i = 1; i < m_controlPoints.size(); ++i) {
                painter.drawLine(m_controlPoints[i-1], m_controlPoints[i]);
            }
        }

        // 绘制控制点
        painter.setBrush(QBrush(QColor(255, 0, 0)));
        painter.setPen(QPen(Qt::black, 1));
        for (int i = 0; i < m_controlPoints.size(); ++i) {
            const QPoint& point = m_controlPoints[i];
            painter.drawEllipse(point, 6, 6);

            // 绘制控制点编号
            painter.setPen(Qt::white);
            painter.setBrush(Qt::NoBrush);
            QString num = QString::number(i+1);
            QRect textRect(point.x()-6, point.y()-6, 12, 12);
            painter.drawText(textRect, Qt::AlignCenter, num);
            painter.setPen(QPen(Qt::black, 1));
        }

        // 绘制提示文字
        if (m_controlPoints.isEmpty()) {
            painter.setPen(Qt::darkGray);
            QString modeText = (m_mode == Smooth) ? "平滑曲线模式" : "折线模式";
            QString instruction = QString("模式: %1\n从左到右点击添加控制点")
                                      .arg(modeText);
            painter.drawText(rect(), Qt::AlignCenter, instruction);
        }

        // 绘制控制点数量提示
        if (m_controlPoints.size() >= 2) {
            painter.setPen(Qt::darkGray);
            QString pointCount = QString("控制点: %1 个").arg(m_controlPoints.size());
            painter.drawText(10, 20, pointCount);

            if (m_mode == Smooth && m_smoothPreviewPoints.size() >= 2) {
                painter.drawText(10, 40, "蓝色: 平滑预览曲线");
            }
        }
    }

    void mousePressEvent(QMouseEvent *event) override {
        if (event->button() == Qt::LeftButton) {
            QPoint point = event->pos();

            if (point.x() >= m_maxX) {
                m_controlPoints.append(point);
                m_maxX = point.x();

                // 如果平滑模式，更新预览曲线
                if (m_mode == Smooth && m_controlPoints.size() >= 2) {
                    updateSmoothPreview();
                }

                update();

                qDebug() << "添加控制点 (" << point.x() << "," << point.y()
                         << ")，总数：" << m_controlPoints.size();
            } else {
                qDebug() << "无法在x<" << m_maxX << "的区域添加点";
            }
        }
    }

private:
    void updateSmoothPreview() {
        if (m_controlPoints.size() < 2) {
            m_smoothPreviewPoints.clear();
            return;
        }

        int previewPoints = 200;
        m_smoothPreviewPoints = generateSmoothPoints(previewPoints);
    }

    QVector<QPoint> generatePolylinePoints(int numPoints) {
        if (m_controlPoints.size() < 2) {
            return QVector<QPoint>();
        }

        QVector<QPoint> points;
        double totalLength = 0;
        QVector<double> segmentLengths;

        for (int i = 1; i < m_controlPoints.size(); ++i) {
            double dx = m_controlPoints[i].x() - m_controlPoints[i-1].x();
            double dy = m_controlPoints[i].y() - m_controlPoints[i-1].y();
            double length = std::sqrt(dx*dx + dy*dy);
            segmentLengths.append(length);
            totalLength += length;
        }

        if (totalLength == 0) {
            return points;
        }

        QVector<int> pointsPerSegment;
        int remainingPoints = numPoints;

        for (int i = 0; i < segmentLengths.size(); ++i) {
            if (i == segmentLengths.size() - 1) {
                pointsPerSegment.append(remainingPoints);
            } else {
                int segPoints = std::max(1, static_cast<int>(std::round(
                                                segmentLengths[i] / totalLength * numPoints)));
                pointsPerSegment.append(segPoints);
                remainingPoints -= segPoints;
            }
        }

        for (int segIdx = 0; segIdx < segmentLengths.size(); ++segIdx) {
            const QPoint& p1 = m_controlPoints[segIdx];
            const QPoint& p2 = m_controlPoints[segIdx + 1];
            int segPoints = pointsPerSegment[segIdx];

            for (int j = 0; j < segPoints; ++j) {
                double t = segPoints > 1 ? static_cast<double>(j) / segPoints : 0;
                int x = static_cast<int>(std::round(p1.x() + t * (p2.x() - p1.x())));
                int y = static_cast<int>(std::round(p1.y() + t * (p2.y() - p1.y())));
                points.append(QPoint(x, y));
            }
        }

        if (points.size() > numPoints) {
            points.resize(numPoints);
        } else if (points.size() < numPoints) {
            QPoint lastPoint = points.isEmpty() ? QPoint(0, 0) : points.last();
            while (points.size() < numPoints) {
                points.append(lastPoint);
            }
        }

        m_generatedPoints = points;
        return points;
    }

    QVector<QPoint> generateSmoothPoints(int numPoints) {
        if (m_controlPoints.size() < 2) {
            return QVector<QPoint>();
        }

        // 两点情况：线性插值
        if (m_controlPoints.size() == 2) {
            const QPoint& p1 = m_controlPoints[0];
            const QPoint& p2 = m_controlPoints[1];
            QVector<QPoint> points;

            for (int i = 0; i < numPoints; ++i) {
                double t = numPoints > 1 ? static_cast<double>(i) / (numPoints - 1) : 0;
                int x = static_cast<int>(std::round(p1.x() + t * (p2.x() - p1.x())));
                int y = static_cast<int>(std::round(p1.y() + t * (p2.y() - p1.y())));
                points.append(QPoint(x, y));
            }

            m_generatedPoints = points;
            return points;
        }

        // 多点情况：Catmull-Rom样条插值
        int n = m_controlPoints.size();

        QVector<double> xs(n), ys(n);
        for (int i = 0; i < n; ++i) {
            xs[i] = static_cast<double>(m_controlPoints[i].x());
            ys[i] = static_cast<double>(m_controlPoints[i].y());
        }

        QVector<QPoint> points;

        // 对每个线段生成平滑点
        for (int segment = 0; segment < n-1; ++segment) {
            int pointsPerSegment = numPoints / (n-1);

            for (int j = 0; j < pointsPerSegment; ++j) {
                double t = static_cast<double>(j) / pointsPerSegment;

                // 获取控制点索引
                int i0 = qMax(0, segment - 1);
                int i1 = segment;
                int i2 = segment + 1;
                int i3 = qMin(n-1, segment + 2);

                // Catmull-Rom样条公式
                double t2 = t * t;
                double t3 = t2 * t;

                // 计算x坐标
                double mx0 = (i1 > 0) ? (xs[i2] - xs[i0]) / 2.0 : 0;
                double mx1 = (i2 < n-1) ? (xs[i3] - xs[i1]) / 2.0 : 0;
                double px = (2*t3 - 3*t2 + 1) * xs[i1] +
                            (-2*t3 + 3*t2) * xs[i2] +
                            (t3 - 2*t2 + t) * mx0 +
                            (t3 - t2) * mx1;

                // 计算y坐标
                double my0 = (i1 > 0) ? (ys[i2] - ys[i0]) / 2.0 : 0;
                double my1 = (i2 < n-1) ? (ys[i3] - ys[i1]) / 2.0 : 0;
                double py = (2*t3 - 3*t2 + 1) * ys[i1] +
                            (-2*t3 + 3*t2) * ys[i2] +
                            (t3 - 2*t2 + t) * my0 +
                            (t3 - t2) * my1;

                points.append(QPoint(static_cast<int>(std::round(px)),
                                     static_cast<int>(std::round(py))));
            }
        }

        // 添加最后一个控制点
        points.append(m_controlPoints.last());

        m_generatedPoints = points;
        return points;
    }

private:
    QVector<QPoint> m_controlPoints;
    QVector<QPoint> m_generatedPoints;
    QVector<QPoint> m_smoothPreviewPoints;
    CurveMode m_mode;
    int m_maxX;
    bool m_showSmoothPreview;
};

// =============================================
// WaveformDrawer 类的成员函数实现
// =============================================
WaveformDrawer::WaveformDrawer(QWidget *parent)
    : QWidget(parent)
    , m_canvasLabel(nullptr)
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
    // Qt的父子关系会自动处理内存释放
}

void WaveformDrawer::setupUI()
{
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

    SimpleCanvas::CurveMode canvasMode = m_isSmoothMode ?
                                             SimpleCanvas::Smooth : SimpleCanvas::Polyline;
    m_canvasLabel->setMode(canvasMode);

    QString tip = m_isSmoothMode ?
                      "平滑曲线模式\n• 每添加一个控制点都会显示平滑预览曲线\n• 控制点之间用虚线连接\n• 蓝色曲线是平滑预览" :
                      "折线模式\n• 控制点之间用实线直接连接\n• 生成指定数量的离散点";

    m_canvasLabel->setToolTip(tip);

    qDebug() << "切换到" << mode << "模式";
}

void WaveformDrawer::onGenerateClicked()
{
    try {
        if (m_canvasLabel->getControlPointsCount() < 2) {
            QMessageBox::warning(this, "生成失败", "请至少添加2个控制点");
            return;
        }

        int numPoints = m_pointCountCombo->currentText().toInt();
        int bitWidth = m_bitLengthEdit->text().toInt();

        if (bitWidth < 4 || bitWidth > 32) {
            QMessageBox::warning(this, "参数错误", "数据宽度必须在4-32位之间");
            m_bitLengthEdit->setText("16");
            return;
        }

        QVector<QPoint> generatedPoints = m_canvasLabel->generateCurvePoints(numPoints);

        if (generatedPoints.isEmpty()) {
            QMessageBox::warning(this, "生成失败", "曲线生成失败，请检查控制点");
            return;
        }

        QVector<int> normalizedData = m_canvasLabel->getNormalizedData(bitWidth);

        if (normalizedData.isEmpty()) {
            QMessageBox::warning(this, "处理失败", "数据归一化失败");
            return;
        }

        emit dataGenerated(normalizedData, bitWidth);

        qDebug() << "=== 波形数据生成验证 ===";
        qDebug() << "数据点数:" << normalizedData.size();
        qDebug() << "数据位宽:" << bitWidth << "位";
        qDebug() << "数据预览 (前20个点):";

        QString previewData;
        int previewCount = qMin(20, normalizedData.size());
        for (int i = 0; i < previewCount; ++i) {
            previewData += QString::number(normalizedData.at(i)) + " ";
            if ((i + 1) % 10 == 0) {
                qDebug().noquote() << previewData;
                previewData.clear();
            }
        }
        if (!previewData.isEmpty()) {
            qDebug().noquote() << previewData;
        }
        qDebug() << "=== 数据预览结束 ===";

        QString mode = m_isSmoothMode ? "平滑曲线" : "折线";
        QMessageBox::information(this, "生成成功",
                                 QString("已生成 %1 个点的%2数据\n位宽: %3位\n控制点: %4个")
                                     .arg(numPoints).arg(mode).arg(bitWidth)
                                     .arg(m_canvasLabel->getControlPointsCount()));

    } catch (const std::exception& e) {
        QMessageBox::critical(this, "生成错误", QString("生成曲线时发生错误：\n%1").arg(e.what()));
    }
}

void WaveformDrawer::onClearClicked()
{
    m_canvasLabel->clearCanvas();
    QMessageBox::information(this, "清除", "画布已清除，请重新添加控制点");
}

void WaveformDrawer::onSaveClicked()
{
    try {
        if (m_canvasLabel->getControlPointsCount() < 2) {
            QMessageBox::warning(this, "保存失败", "请至少添加2个控制点");
            return;
        }

        int numPoints = m_pointCountCombo->currentText().toInt();
        int bitWidth = m_bitLengthEdit->text().toInt();

        if (bitWidth < 4 || bitWidth > 32) {
            QMessageBox::warning(this, "参数错误", "数据宽度必须在4-32位之间");
            m_bitLengthEdit->setText("16");
            return;
        }

        QVector<int> normalizedData = m_canvasLabel->getNormalizedData(bitWidth);

        if (normalizedData.isEmpty()) {
            QMessageBox::warning(this, "处理失败", "没有可保存的数据");
            return;
        }

        QString timestamp = QDateTime::currentDateTime().toString("yyyyMMdd_hhmmss");
        QString defaultName = QString("波形_%1").arg(timestamp);

        QString waveformName = QInputDialog::getText(
            this,
            "保存波形",
            "请输入波形名称:",
            QLineEdit::Normal,
            defaultName
            );

        if (waveformName.isEmpty()) {
            return;
        }

        QString defaultFileName = QString("%1_%2_%3.dat")
                                      .arg(waveformName)
                                      .arg(normalizedData.size())
                                      .arg(bitWidth);

        defaultFileName.replace(QRegularExpression("[\\\\/:*?\"<>|]"), "_");

        QString defaultDir = QCoreApplication::applicationDirPath() + "/waveforms/";
        QDir().mkpath(defaultDir);

        QString filePath = QFileDialog::getSaveFileName(
            this,
            "保存波形数据文件",
            defaultDir + defaultFileName,
            "波形数据文件 (*.dat);;所有文件 (*.*)"
            );

        if (filePath.isEmpty()) {
            return;
        }

        if (!filePath.endsWith(".dat", Qt::CaseInsensitive)) {
            filePath += ".dat";
        }

        if (!saveWaveformToFile(filePath, normalizedData)) {
            QMessageBox::critical(this, "错误", "无法保存波形数据到文件");
            return;
        }

        QJsonObject record;
        record["name"] = waveformName;
        record["description"] = QString("手绘波形，控制点: %1，模式: %2")
                                    .arg(m_canvasLabel->getControlPointsCount())
                                    .arg(m_isSmoothMode ? "平滑" : "折线");
        record["file_path"] = filePath;
        record["point_count"] = normalizedData.size();
        record["bit_width"] = bitWidth;
        record["curve_mode"] = m_isSmoothMode ? "smooth" : "polyline";
        record["control_points"] = m_canvasLabel->getControlPointsCount();
        record["created_at"] = QDateTime::currentDateTime().toString(Qt::ISODate);

        DBManager* dbManager = DBManager::instance();

        if (!dbManager) {
            QMessageBox::critical(this, "错误", "数据库管理器未初始化");
            return;
        }

        int newRecordId = dbManager->saveWaveformRecord(record);

        if (newRecordId > 0) {
            QMessageBox::information(
                this,
                "保存成功",
                QString("波形 '%1' 已保存到数据库\n文件: %2\n记录ID: %3")
                    .arg(waveformName)
                    .arg(QFileInfo(filePath).fileName())
                    .arg(newRecordId)
                );

            emit waveformSaved();

            qDebug() << "=== 波形数据保存成功 ===";
            qDebug() << "名称:" << waveformName;
            qDebug() << "文件路径:" << filePath;
            qDebug() << "记录ID:" << newRecordId;
            qDebug() << "数据点数:" << normalizedData.size();
            qDebug() << "=========================";

        } else {
            QString errorMsg = dbManager->lastError();
            if (errorMsg.isEmpty()) errorMsg = "未知错误";
            QMessageBox::critical(
                this,
                "保存失败",
                QString("保存到数据库失败:\n%1").arg(errorMsg)
                );
        }

    } catch (const std::exception& e) {
        QMessageBox::critical(
            this,
            "保存错误",
            QString("保存数据时发生错误：\n%1").arg(e.what())
            );
    }
}

bool WaveformDrawer::saveWaveformToFile(const QString& filePath, const QVector<int>& data)
{
    if (filePath.isEmpty() || data.isEmpty()) {
        return false;
    }

    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        qWarning() << "无法打开文件:" << filePath << "错误:" << file.errorString();
        return false;
    }

    QTextStream out(&file);
    out.setEncoding(QStringConverter::Utf8);

    out << "# 波形数据文件\n";
    out << "# 生成时间: " << QDateTime::currentDateTime().toString() << "\n";
    out << "# 数据点数: " << data.size() << "\n";
    out << "# 数据格式: 十进制整数\n";
    out << "=====================\n";

    for (int i = 0; i < data.size(); ++i) {
        out << data[i];
        if (i < data.size() - 1) {
            out << ",";
        }

        if ((i + 1) % 10 == 0) {
            out << "\n";
        }
    }

    file.close();

    qDebug() << "文件保存成功:" << filePath << "数据点数:" << data.size();
    return true;
}

bool WaveformDrawer::saveWaveformToDatabase(const QString& name,
                                            const QVector<int>& data,
                                            int bitWidth)
{
    if (data.isEmpty() || name.isEmpty() || bitWidth < 1) {
        return false;
    }

    QString timestamp = QDateTime::currentDateTime().toString("yyyyMMdd_hhmmss");
    QString fileName = QString("%1_%2bit_%3.dat")
                           .arg(name)
                           .arg(bitWidth)
                           .arg(timestamp);

    fileName.replace(QRegularExpression("[\\\\/:*?\"<>|]"), "_");

    QString dataDir = QCoreApplication::applicationDirPath() + "/waveform_data/";
    QDir().mkpath(dataDir);

    QString filePath = dataDir + fileName;

    if (!saveWaveformToFile(filePath, data)) {
        return false;
    }

    QJsonObject record;
    record["name"] = name;
    record["file_path"] = filePath;
    record["point_count"] = data.size();
    record["bit_width"] = bitWidth;
    record["curve_mode"] = m_isSmoothMode ? "smooth" : "polyline";
    record["created_at"] = QDateTime::currentDateTime().toString(Qt::ISODate);

    DBManager* db = DBManager::instance();
    if (!db) {
        return false;
    }

    int recordId = db->saveWaveformRecord(record);
    return (recordId > 0);
}


