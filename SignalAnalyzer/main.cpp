#include "mainwindow.h"
#include "dbmanager.h"
#include <QApplication>
#include <QLocale>
#include <QDebug>
#include <QTranslator>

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
            QJsonObject record = db->getWaveformRecord(recordId);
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

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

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
