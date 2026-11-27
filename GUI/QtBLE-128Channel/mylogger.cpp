#include "mylogger.h"
#include <QDateTime>

#include <QApplication>


bool ensureLogDirExists(const QString &logPath) {
    QFileInfo fileInfo(logPath);
    QDir logDir(fileInfo.absolutePath());

    if (!logDir.exists()) {
        qDebug() << "Log directory not exist, creating:" << logDir.absolutePath();
        return logDir.mkpath(".");  // 递归创建所有不存在的父目录
    }
    return true;
}
MyLogger::MyLogger()
{
    using namespace QsLogging;
    Logger& logger = Logger::instance();

    // 设置日志级别（TraceLevel/DebugLevel/InfoLevel/WarnLevel/ErrorLevel/FatalLevel/OffLevel）
    logger.setLoggingLevel(QsLogging::InfoLevel);   // :ml-citation{ref="1,2" data="citationList"}


    // 创建带时间戳的日志文件名
    const QString timestamp = QDateTime::currentDateTime().toString("yyyy-MM-dd-hhmmss");
    const QString logName = QString("Logs/Ble_%1.log").arg(timestamp);

    // 配置日志输出路径
    const QString logPath = QDir(QCoreApplication::applicationDirPath())
            .filePath(logName);   // :ml-citation{ref="3" data="citationList"}

    if (!ensureLogDirExists(logPath)) {
            qCritical() << "Failed to create log directory!";
            return;
        }

    // 输出到文件（支持自动分割）
    DestinationPtr fileDestination(DestinationFactory::MakeFileDestination(
                                       logPath,
                                       EnableLogRotation,                    // 启用分割
                                       MaxSizeBytes(5 * 1024 * 1024),        // 单个文件最大5MB
                                       MaxOldLogCount(100)                     // 保留100个旧日志文件
                                       ));   // :ml-citation{ref="1,3" data="citationList"}

    logger.addDestination(fileDestination);

    // 可选：输出到调试窗口（IDE控制台）
    DestinationPtr debugDestination(DestinationFactory::MakeDebugOutputDestination());
    logger.addDestination(debugDestination);   // :ml-citation{ref="3,6" data="citationList"}

    QLOG_INFO() << "app start.";

}

//MyLogger::~MyLogger()
//{
//    QsLogging::Logger::destroyInstance();
//}
