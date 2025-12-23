//波形绘制
//完成平滑曲线（三次样条插值）和折线（线性插值）

//真正的想要记录一条平滑曲线的数据--只需要记录其中的关键点
//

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
// =============================================
// SimpleCanvas 类的完整定义（只定义一次！）
// =============================================
class SimpleCanvas : public QWidget
{
public:
    enum CurveMode {
        Smooth,     // 平滑曲线模式
        Polyline    // 折线模式
    };

    explicit SimpleCanvas(QWidget *parent = nullptr) : QWidget(parent) {
        setMinimumSize(400, 300);
        setStyleSheet("background-color: white; border: 1px solid gray;");
        m_controlPoints.clear();
        m_generatedPoints.clear();
        m_mode = Smooth;
        m_maxX = -1;
    }

    void setMode(CurveMode mode) {
        m_mode = mode;
        update();
    }

    void clearCanvas() {
        m_controlPoints.clear();
        m_generatedPoints.clear();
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

        // 计算Y坐标的最大最小值和中点（水平中轴线）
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
            // 基于水平中轴对称翻转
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
        painter.setPen(QPen(Qt::lightGray, 1, Qt::DotLine));
        for (int x = 0; x < width(); x += 20) {
            painter.drawLine(x, 0, x, height());
        }
        for (int y = 0; y < height(); y += 20) {
            painter.drawLine(0, y, width(), y);
        }

        // 绘制生成的曲线
        if (!m_generatedPoints.isEmpty()) {
            if (m_mode == Polyline) {
                painter.setPen(QPen(QColor(0, 128, 0), 2));
            } else {
                painter.setPen(QPen(QColor(0, 0, 255), 2));
            }

            for (int i = 1; i < m_generatedPoints.size(); ++i) {
                painter.drawLine(m_generatedPoints[i-1], m_generatedPoints[i]);
            }
        }

        // 绘制控制点连接线
        if (m_controlPoints.size() > 1) {
            if (m_mode == Polyline) {
                painter.setPen(QPen(QColor(100, 100, 100), 1, Qt::SolidLine));
            } else {
                painter.setPen(QPen(QColor(100, 100, 100), 1, Qt::DashLine));
            }

            for (int i = 1; i < m_controlPoints.size(); ++i) {
                painter.drawLine(m_controlPoints[i-1], m_controlPoints[i]);
            }
        }

        // 绘制控制点
        painter.setBrush(QBrush(QColor(255, 0, 0)));
        painter.setPen(QPen(Qt::black, 1));
        for (const auto& point : m_controlPoints) {
            painter.drawEllipse(point, 5, 5);
        }

        // 绘制提示文字
        if (m_controlPoints.isEmpty()) {
            painter.setPen(Qt::black);
            painter.drawText(rect(), Qt::AlignCenter, "点击添加控制点\n从左到右依次点击");
        }
    }

    void mousePressEvent(QMouseEvent *event) override {
        if (event->button() == Qt::LeftButton) {
            QPoint point = event->pos();

            if (point.x() >= m_maxX) {
                m_controlPoints.append(point);
                m_maxX = point.x();
                update();

                qDebug() << "添加控制点 (" << point.x() << "," << point.y()
                         << ")，总数：" << m_controlPoints.size();
            } else {
                qDebug() << "无法在x<" << m_maxX << "的区域添加点";
            }
        }
    }

private:
    QVector<QPoint> generatePolylinePoints(int numPoints) {
        if (m_controlPoints.size() < 2) {
            return QVector<QPoint>();
        }

        QVector<QPoint> points;

        // 计算折线总长度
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

        // 计算每段应该分配的点数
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

        // 生成点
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

        // 调整点数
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

        // 多点情况：三次样条插值
        int n = m_controlPoints.size();
        QVector<double> x(n), y(n);

        for (int i = 0; i < n; ++i) {
            x[i] = m_controlPoints[i].x();
            y[i] = m_controlPoints[i].y();
        }

        // 计算基于距离的参数t
        QVector<double> t(n, 0.0);
        for (int i = 1; i < n; ++i) {
            double dx = x[i] - x[i-1];
            double dy = y[i] - y[i-1];
            t[i] = t[i-1] + std::sqrt(dx*dx + dy*dy);
        }

        double totalLength = t[n-1];
        if (totalLength == 0) totalLength = 1.0;
        for (int i = 0; i < n; ++i) {
            t[i] /= totalLength;
        }

        // 生成均匀分布的t值
        QVector<QPoint> points;
        for (int i = 0; i < numPoints; ++i) {
            double s = numPoints > 1 ? static_cast<double>(i) / (numPoints - 1) : 0;

            // 找到当前s所在的区间
            int interval = 0;
            while (interval < n - 1 && t[interval + 1] < s) {
                ++interval;
            }
            interval = std::min(interval, n - 2);

            // 区间内的局部参数
            double h = t[interval + 1] - t[interval];
            if (h == 0) {
                points.append(m_controlPoints[interval]);
                continue;
            }
            double u = (s - t[interval]) / h;

            // 三次样条基函数
            double b0 = 2 * std::pow(u, 3) - 3 * u * u + 1;
            double b1 = std::pow(u, 3) - 2 * u * u + u;
            double b2 = -2 * std::pow(u, 3) + 3 * u * u;
            double b3 = std::pow(u, 3) - u * u;

            // 计算导数
            double dx_i = getDerivative(x, t, interval);
            double dx_j = getDerivative(x, t, interval + 1);
            double dy_i = getDerivative(y, t, interval);
            double dy_j = getDerivative(y, t, interval + 1);

            // 计算当前点坐标
            double px = b0 * x[interval] + b1 * h * dx_i + b2 * x[interval + 1] + b3 * h * dx_j;
            double py = b0 * y[interval] + b1 * h * dy_i + b2 * y[interval + 1] + b3 * h * dy_j;

            points.append(QPoint(static_cast<int>(std::round(px)),
                                 static_cast<int>(std::round(py))));
        }

        m_generatedPoints = points;
        return points;
    }

    double getDerivative(const QVector<double>& coords, const QVector<double>& t, int i) {
        int n = coords.size();
        if (n < 2) return 0.0;

        if (i == 0) {
            double dt = t[1] - t[0];
            return dt == 0 ? 0.0 : (coords[1] - coords[0]) / dt;
        } else if (i == n - 1) {
            double dt = t[n-1] - t[n-2];
            return dt == 0 ? 0.0 : (coords[n-1] - coords[n-2]) / dt;
        } else {
            double dt = t[i+1] - t[i-1];
            return dt == 0 ? 0.0 : (coords[i+1] - coords[i-1]) / dt;
        }
    }

private:
    QVector<QPoint> m_controlPoints;
    QVector<QPoint> m_generatedPoints;
    CurveMode m_mode;
    int m_maxX;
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

    // 设置画布模式
    SimpleCanvas::CurveMode canvasMode = m_isSmoothMode ?
                                             SimpleCanvas::Smooth : SimpleCanvas::Polyline;
    m_canvasLabel->setMode(canvasMode);

    m_canvasLabel->setToolTip(QString("当前模式: %1").arg(mode));
}

void WaveformDrawer::onGenerateClicked()
{
    try {
        // 检查是否有足够的控制点
        if (m_canvasLabel->getControlPointsCount() < 2) {
            QMessageBox::warning(this, "生成失败", "请至少添加2个控制点");
            return;
        }

        int numPoints = m_pointCountCombo->currentText().toInt();
        int bitWidth = m_bitLengthEdit->text().toInt();

        // 验证数据宽度
        if (bitWidth < 4 || bitWidth > 32) {
            QMessageBox::warning(this, "参数错误", "数据宽度必须在4-32位之间");
            m_bitLengthEdit->setText("16");
            return;
        }

        // 生成曲线点
        QVector<QPoint> generatedPoints = m_canvasLabel->generateCurvePoints(numPoints);

        if (generatedPoints.isEmpty()) {
            QMessageBox::warning(this, "生成失败", "曲线生成失败，请检查控制点");
            return;
        }

        // 获取归一化数据
        QVector<int> normalizedData = m_canvasLabel->getNormalizedData(bitWidth);

        if (normalizedData.isEmpty()) {
            QMessageBox::warning(this, "处理失败", "数据归一化失败");
            return;
        }

        // 发射信号
        emit dataGenerated(normalizedData, bitWidth);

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
        // 检查是否有生成的数据
        if (m_canvasLabel->getControlPointsCount() < 2) {
            QMessageBox::warning(this, "保存失败", "请先生成曲线数据");
            return;
        }

        int numPoints = m_pointCountCombo->currentText().toInt();
        int bitWidth = m_bitLengthEdit->text().toInt();

        // 获取归一化数据
        QVector<int> normalizedData = m_canvasLabel->getNormalizedData(bitWidth);

        if (normalizedData.isEmpty()) {
            QMessageBox::warning(this, "保存失败", "没有可保存的数据");
            return;
        }

        // 模拟保存功能 - 实际应该弹出文件对话框
        QString mode = m_isSmoothMode ? "平滑曲线" : "折线";

        // 显示数据预览
        QString preview;
        for (int i = 0; i < qMin(10, normalizedData.size()); ++i) {
            preview += QString::number(normalizedData[i]) + " ";
        }
        if (normalizedData.size() > 10) {
            preview += "...";
        }

        QMessageBox::information(this, "保存预览",
                                 QString("将保存 %1 个点的%2数据\n位宽: %3位\n数据预览: %4")
                                     .arg(numPoints).arg(mode).arg(bitWidth).arg(preview));

        // 实际保存到文件的代码
        // QString fileName = QFileDialog::getSaveFileName(this, "保存波形数据", "", "文本文件 (*.txt)");
        // if (!fileName.isEmpty()) {
        //     QFile file(fileName);
        //     if (file.open(QIODevice::WriteOnly)) {
        //         QTextStream out(&file);
        //         for (int value : normalizedData) {
        //             out << value << "\n";
        //         }
        //         file.close();
        //     }
        // }

    } catch (const std::exception& e) {
        QMessageBox::critical(this, "保存错误", QString("保存数据时发生错误：\n%1").arg(e.what()));
    }
}


