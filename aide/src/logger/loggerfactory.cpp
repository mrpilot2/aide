

#include <iostream>
#include <mutex>
#include <vector>

#include <QCoreApplication>
#include <QDir>
#include <QStandardPaths>
#include <QString>

#include <aide/logger/loggerfactory.hpp>
#include <aide/logger/qtlogsink.hpp>

#include "logger.hpp"

using aide::LoggerPtr;
using aide::core::LoggerFactory;

std::map<std::string, LoggerPtr>& LoggerFactory::getLoggers()
{
    static std::map<std::string, LoggerPtr> loggers = {{}};
    return loggers;
}

LoggerPtr LoggerFactory::createLogger()
{
    return createLogger("aide");
}

LoggerPtr LoggerFactory::createLogger(const std::string& loggerName)
{
    static std::mutex mutex;
    const std::scoped_lock lock{mutex};

    auto& loggers = getLoggers();
    if (const auto it = loggers.find(loggerName); it != loggers.end()) {
        return it->second;
    }
    return loggers.emplace(loggerName, setupLogger(loggerName)).first->second;
}

LoggerPtr LoggerFactory::setupLogger(const std::string& loggerName)
{
    const auto resolvedLogFilePath = resolveLogFilePath();

    if (resolvedLogFilePath) {
        const FileName logPath(*resolvedLogFilePath);

        auto logger =
            std::make_shared<Logger>(logPath, LoggerName(loggerName),
                                     std::vector{logSink().spdlogSink()});

        if (loggerName == "aide") {
            logger->info("Configured logger to log to file {}", logPath());
            logger->flush();
        }
        return logger;
    }
    return std::make_shared<Logger>(FileName("aide.log"),
                                    LoggerName(loggerName),
                                    std::vector{logSink().spdlogSink()});
}

aide::QtLogSink& LoggerFactory::logSink()
{
    static QtLogSink sink;
    return sink;
}

void LoggerFactory::disableLoggingToConsole()
{
    Logger::disableLoggingToConsole();
}

void LoggerFactory::enableLoggingToConsole()
{
    Logger::enableLoggingToConsole();
}

std::optional<std::string> LoggerFactory::logFilePath()
{
    return resolveLogFilePath();
}

std::optional<std::string> LoggerFactory::resolveLogFilePath()
{
    QString logLocation(
        QStandardPaths::writableLocation(QStandardPaths::CacheLocation));

    bool success = tryToCreateLogLocationIfItDoesNotExist(logLocation);

    if (!success) {
        logLocation =
            QStandardPaths::writableLocation(QStandardPaths::TempLocation);
        success = tryToCreateLogLocationIfItDoesNotExist(logLocation);
    }

    if (!success) { return std::nullopt; }

    return logLocation.append("/")
        .append(QCoreApplication::applicationName())
        .append(".log")
        .toStdString();
}

bool LoggerFactory::tryToCreateLogLocationIfItDoesNotExist(
    const QString& logLocation)
{
    if (!logLocation.isEmpty()) {
        const QDir d;
        if (!d.mkpath(logLocation)) {
            std::cerr << "Could not create standard log directory: "
                      << logLocation.toStdString()
                      << ". Trying to log into temp directory instead. If this "
                         "also does not work no file logging will happen.";
            return false;
        }
        return true;
    }
    return false;
}
