#include "mainwindow.h"
#include "dbmanager.h"
#include <QApplication>
#include <QLocale>
#include <QDebug>
#include <QTranslator>
#include <cmath>
#include <QVector>
#include <QRandomGenerator>
#include <QDir>
#include <QFile>
#include <QTextStream>
#include <QCryptographicHash>
#include <QDateTime>
#include <QThread>

void testDatabaseConnection() {
    qDebug() << "=== 开始数据库连接测试 ===";

    // 获取数据库管理器实例
    DBManager* db = DBManager::instance();

    // 🔴 关键修改：使用无参数的连接函数
    bool connected = db->connectToDatabase();

    if (connected) {
        qDebug() << "✅ 数据库连接成功！";

        // 测试1：保存一条记录
        QJsonObject testRecord;
        testRecord["name"] = "测试波形";
        testRecord["file_path"] = "data/test.wf";
        testRecord["point_count"] = 256;
        testRecord["bit_width"] = 16;
        testRecord["curve_mode"] = "smooth";
        testRecord["control_points"] = 5;
        testRecord["description"] = "这是一个测试波形";

        int recordId = db->saveWaveformRecord(testRecord);
        if (recordId > 0) {
            qDebug() << "✅ 保存记录成功，ID:" << recordId;

            // 测试2：查询刚保存的记录
            QJsonObject record = db->getWaveformRecordById(recordId);
            if (!record.isEmpty()) {
                qDebug() << "✅ 查询记录成功";
                qDebug() << "  名称:" << record.value("name").toString();
                qDebug() << "  点数:" << record.value("point_count").toInt();
            }
        }

        // 测试3：搜索所有记录
        QVector<QJsonObject> allRecords = db->searchWaveformRecords("");
        qDebug() << "✅ 搜索到" << allRecords.size() << "条记录";

        // 测试4：获取总记录数
        int total = db->getTotalCount();
        qDebug() << "✅ 总记录数:" << total;

    } else {
        qDebug() << "❌ 数据库连接失败:" << db->lastError();
    }

    qDebug() << "=== 数据库测试完成 ===";
}

// 波形数据生成函数
QVector<int> generateWaveformData(const QString& type, int pointCount, int bitWidth)
{
    QVector<int> data;
    int maxValue = (1 << (bitWidth - 1)) - 1;  // 根据位宽计算最大值

    if (type == "sine") {
        // 正弦波
        for (int i = 0; i < pointCount; ++i) {
            double value = sin(i * 2 * M_PI / pointCount) * maxValue;
            data.append(static_cast<int>(value + maxValue));
        }
    } else if (type == "cosine") {
        // 余弦波
        for (int i = 0; i < pointCount; ++i) {
            double value = cos(i * 2 * M_PI / pointCount) * maxValue;
            data.append(static_cast<int>(value + maxValue));
        }
    } else if (type == "sawtooth") {
        // 锯齿波
        for (int i = 0; i < pointCount; ++i) {
            double value = (2.0 * (i % (pointCount / 4)) / (pointCount / 4.0) - 1.0) * maxValue;
            data.append(static_cast<int>(value + maxValue));
        }
    } else if (type == "square") {
        // 方波
        for (int i = 0; i < pointCount; ++i) {
            double value = (sin(i * 2 * M_PI / pointCount) >= 0) ? maxValue : -maxValue;
            data.append(static_cast<int>(value + maxValue));
        }
    } else if (type == "triangle") {
        // 三角波
        for (int i = 0; i < pointCount; ++i) {
            double t = fmod(2.0 * i / pointCount, 2.0);
            double value = (t < 1.0) ? (2 * t - 1) : (3 - 2 * t);
            data.append(static_cast<int>(value * maxValue + maxValue));
        }
    } else if (type == "ecg") {
        // 模拟心电图
        for (int i = 0; i < pointCount; ++i) {
            double t = static_cast<double>(i) / pointCount;
            double value = 0;

            // 模拟心电图波形
            double heartbeat = fmod(t * 10, 1.0);
            if (heartbeat < 0.1) {
                value = 0.3 * sin(heartbeat * 100) + 0.1;  // P波
            } else if (heartbeat < 0.2) {
                value = 0;  // PR段
            } else if (heartbeat < 0.3) {
                value = 0.8 * sin((heartbeat - 0.2) * 50);  // QRS波
            } else if (heartbeat < 0.4) {
                value = 0.2 * sin((heartbeat - 0.3) * 30);  // T波
            } else {
                value = 0.05;  // 基线
            }

            data.append(static_cast<int>((value + 0.5) * maxValue));
        }
    } else {
        // 随机噪声波
        for (int i = 0; i < pointCount; ++i) {
            double value = (QRandomGenerator::global()->generateDouble() * 2 - 1) * maxValue;
            data.append(static_cast<int>(value + maxValue));
        }
    }

    return data;
}

// 获取波形中文名
QString getChineseWaveformName(const QString& type)
{
    static QMap<QString, QString> nameMap = {
        {"sine", "正弦波"},
        {"cosine", "余弦波"},
        {"sawtooth", "锯齿波"},
        {"square", "方波"},
        {"triangle", "三角波"},
        {"ecg", "心电波"},
        {"noise", "噪声波"}
    };
    return nameMap.value(type, "波形");
}

// 计算文件哈希
QString calculateFileHash(const QString& filePath)
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly))
        return QString();

    QCryptographicHash hash(QCryptographicHash::Md5);
    if (hash.addData(&file)) {
        return QString::fromLatin1(hash.result().toHex());
    }
    return QString();
}

// 保存波形数据到文件
bool saveWaveformToFile(const QVector<int>& data, const QString& filePath)
{
    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text))
        return false;

    QTextStream out(&file);
    for (int value : data) {
        out << value << "\n";
    }
    file.close();
    return true;
}

// 批量生成波形数据的函数
void generateBatchWaveforms(int count = 10)
{
    qDebug() << "开始批量生成" << count << "个波形数据...";

    DBManager* dbManager = DBManager::instance();
    if (!dbManager) {
        qCritical() << "数据库管理器未初始化";
        return;
    }

    // 波形类型选项
    QStringList waveformTypes = {"sine", "cosine", "sawtooth", "square", "triangle", "ecg", "noise"};

    // 创建波形保存目录
    QString waveformsDir = QCoreApplication::applicationDirPath() + "/waveforms";
    QDir dir(waveformsDir);
    if (!dir.exists()) {
        if (dir.mkpath(".")) {
            qDebug() << "创建波形目录:" << waveformsDir;
        } else {
            qCritical() << "无法创建波形目录:" << waveformsDir;
            return;
        }
    }

    int successCount = 0;

    for (int i = 0; i < count; ++i) {
        // 随机选择波形参数
        QString type = waveformTypes[QRandomGenerator::global()->bounded(waveformTypes.size())];
        int pointCount = 200 + QRandomGenerator::global()->bounded(800);  // 200-1000点
        int bitWidth = (QRandomGenerator::global()->bounded(2) == 0) ? 8 : 16;
        QString curveMode = (QRandomGenerator::global()->bounded(2) == 0) ? "smooth" : "polyline";
        int controlPoints = (curveMode == "smooth") ? 0 : (3 + QRandomGenerator::global()->bounded(6));

        // 生成波形数据
        QVector<int> waveformData = generateWaveformData(type, pointCount, bitWidth);

        // 生成文件名和时间戳
        QString timestamp = QDateTime::currentDateTime().toString("yyyyMMdd_hhmmss");
        QString fileName = QString("%1_%2_%3.dat").arg(
            getChineseWaveformName(type),
            timestamp,
            QString::number(QRandomGenerator::global()->bounded(1000)));
        QString filePath = dir.absoluteFilePath(fileName);

        // 保存到文件
        if (saveWaveformToFile(waveformData, filePath)) {
            // 创建数据库记录
            QJsonObject record;
            record["name"] = QString("%1_%2").arg(getChineseWaveformName(type)).arg(i+1);
            record["description"] = QString("手绘波形，控制点：%1，模式：%2").arg(controlPoints)
                                        .arg((curveMode == "smooth") ? "平滑" : "折线");
            record["file_path"] = filePath;
            record["file_hash"] = calculateFileHash(filePath);
            record["point_count"] = pointCount;
            record["bit_width"] = bitWidth;
            record["curve_mode"] = curveMode;
            record["control_points"] = controlPoints;
            record["tags"] = (i % 3 == 0) ? "测试,批量生成" : "批量生成";
            record["is_favorite"] = (i % 5 == 0);

            if (dbManager->saveWaveformRecord(record)) {
                successCount++;
                qDebug() << QString("✓ 生成第%1个波形: %2, 点数:%3, 位宽:%4, 文件:%5")
                                .arg(i+1)
                                .arg(getChineseWaveformName(type))
                                .arg(pointCount)
                                .arg(bitWidth)
                                .arg(fileName);
            } else {
                qWarning() << "保存记录失败:" << record["name"].toString();
            }
        } else {
            qWarning() << "保存文件失败:" << filePath;
        }

        // 轻微延迟
        QThread::msleep(5);
    }

    qDebug() << "✅ 波形数据生成完成! 成功生成" << successCount << "/" << count << "个波形";
    qDebug() << "📁 文件保存在:" << waveformsDir;
}

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    // 初始化数据库
    DBManager* dbManager = DBManager::instance();
    if (!dbManager->connectToDatabase()) {
        qCritical() << "数据库初始化失败!";
        return 1;
    }

    /**************************************************************
     * 批量生成测试数据的代码（需要时取消注释，生成完成后重新注释掉）
     **************************************************************/
/*
    qDebug() << "========================================================";
    qDebug() << "开始生成测试波形数据...";
    qDebug() << "========================================================";

    // 在这里指定要生成的数量
    int generateCount = 2000;  // 生成20个波形
    generateBatchWaveforms(generateCount);

    qDebug() << "========================================================";
    qDebug() << "测试数据生成完成!";
    qDebug() << "========================================================";
*/
    // 设置应用程序信息
    a.setApplicationName("SignalAnalyzer");
    a.setApplicationVersion("1.0.0");
    a.setOrganizationName("FiredCockscomb");

    // 如果图标不存在，可以注释掉这行
    // a.setWindowIcon(QIcon(":/icons/app_icon.png"));

    QTranslator translator;
    const QStringList uiLanguages = QLocale::system().uiLanguages();
    for (const QString &locale : uiLanguages) {
        const QString baseName = "SignalAnalyzer_" + QLocale(locale).name();
        if (translator.load(":/i18n/" + baseName)) {
            a.installTranslator(&translator);
            break;
        }
    }

    testDatabaseConnection();
    MainWindow w;
    w.show();
    return a.exec();
}
