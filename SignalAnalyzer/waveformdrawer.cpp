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
#include <QInputDialog>       // 🔴 添加：用于QInputDialog
#include <QJsonObject>        // 🔴 添加：用于QJsonObject
#include <QJsonValue>         // 🔴 添加：用于JSON操作
#include <QDateTime>          // 🔴 添加：用于QDateTime
#include <QFileDialog>        // 🔴 添加：用于文件对话框
#include "dbmanager.h"
// =============================================
// SimpleCanvas 类的完整定义（只定义一次！）
// =============================================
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

        // === 新增代码：开始 ===
        // 在应用程序输出/命令行中打印生成的数据，用于验证
        qDebug() << "=== 波形数据生成验证 ===";
        qDebug() << "数据点数:" << normalizedData.size();
        qDebug() << "数据位宽:" << bitWidth << "位";
        qDebug() << "数据预览 (前20个点):";

        QString previewData;
        int previewCount = qMin(20, normalizedData.size());
        for (int i = 0; i < previewCount; ++i) {
            previewData += QString::number(normalizedData.at(i)) + " ";
            // 每10个点换行，方便查看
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
        // 1. 检查是否有足够的控制点
        if (m_canvasLabel->getControlPointsCount() < 2) {
            QMessageBox::warning(this, "保存失败", "请至少添加2个控制点");
            return;
        }

        // 2. 获取参数
        int numPoints = m_pointCountCombo->currentText().toInt();
        int bitWidth = m_bitLengthEdit->text().toInt();

        // 验证参数
        if (bitWidth < 4 || bitWidth > 32) {
            QMessageBox::warning(this, "参数错误", "数据宽度必须在4-32位之间");
            m_bitLengthEdit->setText("16");
            return;
        }

        // 3. 生成归一化数据
        QVector<int> normalizedData = m_canvasLabel->getNormalizedData(bitWidth);

        if (normalizedData.isEmpty()) {
            QMessageBox::warning(this, "处理失败", "没有可保存的数据");
            return;
        }

        // 4. 获取波形名称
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
            return; // 用户取消了输入
        }

        // 5. 获取保存路径 - 用户可以选择路径
        QString defaultFileName = QString("%1_%2_%3.dat")
                                      .arg(waveformName)
                                      .arg(normalizedData.size())
                                      .arg(bitWidth);

        // 替换文件名中的非法字符
        defaultFileName.replace(QRegularExpression("[\\\\/:*?\"<>|]"), "_");

        // 默认保存到程序目录下的 waveforms 文件夹
        QString defaultDir = QCoreApplication::applicationDirPath() + "/waveforms/";
        QDir().mkpath(defaultDir);  // 确保目录存在

        // 弹出文件保存对话框
        QString filePath = QFileDialog::getSaveFileName(
            this,
            "保存波形数据文件",
            defaultDir + defaultFileName,
            "波形数据文件 (*.dat);;所有文件 (*.*)"
            );

        if (filePath.isEmpty()) {
            return; // 用户取消了保存
        }

        // 确保文件扩展名
        if (!filePath.endsWith(".dat", Qt::CaseInsensitive)) {
            filePath += ".dat";
        }

        // 6. 将数据保存到本地文件
        if (!saveWaveformToFile(filePath, normalizedData)) {
            QMessageBox::critical(this, "错误", "无法保存波形数据到文件");
            return;
        }

        // 7. 准备元数据
        QJsonObject record;
        record["name"] = waveformName;
        record["description"] = QString("手绘波形，控制点: %1，模式: %2")
                                    .arg(m_canvasLabel->getControlPointsCount())
                                    .arg(m_isSmoothMode ? "平滑" : "折线");
        record["file_path"] = filePath;  // 🔴 关键：添加 file_path
        record["point_count"] = normalizedData.size();
        record["bit_width"] = bitWidth;
        record["curve_mode"] = m_isSmoothMode ? "smooth" : "polyline";
        record["control_points"] = m_canvasLabel->getControlPointsCount();
        record["created_at"] = QDateTime::currentDateTime().toString(Qt::ISODate);

        // 8. 调用数据库管理器保存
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

            // 发射保存成功信号
            emit waveformSaved();

            // 在控制台显示验证信息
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

bool WaveformDrawer::saveWaveformToDatabase(const QString& name,
                                            const QVector<int>& data,
                                            int bitWidth)
{
    if (data.isEmpty() || name.isEmpty() || bitWidth < 1) {
        return false;
    }

    // 1. 生成文件路径
    QString timestamp = QDateTime::currentDateTime().toString("yyyyMMdd_hhmmss");
    QString fileName = QString("%1_%2bit_%3.dat")
                           .arg(name)
                           .arg(bitWidth)
                           .arg(timestamp);

    fileName.replace(QRegularExpression("[\\\\/:*?\"<>|]"), "_");

    QString dataDir = QCoreApplication::applicationDirPath() + "/waveform_data/";
    QDir().mkpath(dataDir);

    QString filePath = dataDir + fileName;

    // 2. 保存数据到文件
    if (!saveWaveformToFile(filePath, data)) {
        return false;
    }

    // 3. 准备数据库记录
    QJsonObject record;
    record["name"] = name;
    record["file_path"] = filePath;
    record["point_count"] = data.size();
    record["bit_width"] = bitWidth;
    record["curve_mode"] = m_isSmoothMode ? "smooth" : "polyline";
    record["created_at"] = QDateTime::currentDateTime().toString(Qt::ISODate);

    // 4. 保存到数据库
    DBManager* db = DBManager::instance();
    if (!db) {
        return false;
    }

    int recordId = db->saveWaveformRecord(record);
    return (recordId > 0);
}



// 在 waveformdrawer.cpp 末尾添加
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

    // 写入文件头信息
    out << "# 波形数据文件\n";
    out << "# 生成时间: " << QDateTime::currentDateTime().toString() << "\n";
    out << "# 数据点数: " << data.size() << "\n";
    out << "# 数据格式: 十进制整数\n";
    out << "=====================\n";

    // 写入数据
    for (int i = 0; i < data.size(); ++i) {
        out << data[i];
        if (i < data.size() - 1) {
            out << ",";
        }

        // 每10个数据换行
        if ((i + 1) % 10 == 0) {
            out << "\n";
        }
    }

    file.close();

    qDebug() << "文件保存成功:" << filePath << "数据点数:" << data.size();
    return true;
}
