#include "mainwindow.h"
#include "dbmanager.h"


#include <QApplication>
#include <QLocale>
#include <QDebug>
#include <QMessageBox>
#include <QTranslator>
#include <QtSerialPort/QSerialPortInfo>

void testDatabaseConnection() {
    qDebug() << "=== 开始数据库连接测试 ===";

    // 获取数据库管理器实例
    DBManager* db = DBManager::instance();

    // 连接到数据库（参数根据您的MariaDB设置修改）
    bool connected = db->connectToDatabase(
        "localhost",     // 主机名
        "signal_analyzer", // 数据库名
        "root",          // 用户名
        "123512"               // 密码（如果设置了密码，填在这里）
        );

    if (connected) {
        qDebug() << "✅ 数据库连接成功！";

        // 测试1：保存一条记录
        QJsonObject testRecord;
        testRecord["name"] = "测试波形";
        testRecord["file_path"] = "/data/test.wf";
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

        // 显示错误信息
        QMessageBox::critical(nullptr, "数据库错误",
                              "无法连接到数据库:\n" + db->lastError() +
                                  "\n\n请检查:\n"
                                  "1. MariaDB服务是否运行\n"
                                  "2. 数据库用户名密码是否正确\n"
                                  "3. 数据库'signal_analyzer'是否存在");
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
    a.setWindowIcon(QIcon(":/icons/app_icon.png"));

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
