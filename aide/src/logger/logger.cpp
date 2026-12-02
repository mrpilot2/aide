#include "logger.hpp"

#include <memory>
#include <utility>
#include <vector>

#include <spdlog/logger.h>
#include <spdlog/sinks/rotating_file_sink.h>
#include <spdlog/sinks/stdout_color_sinks.h>

using aide::Logger;

static constexpr unsigned int maxFileSizeInMB{1024 * 1024 * 5};
static constexpr uint16_t maxNumberOfFiles{3};

bool Logger::m_disableLoggingToConsole{false};

Logger::Logger()
    : Logger(FileName("aide.log"), LoggerName("aide"))
{}

Logger::Logger(const FileName& fileName)
    : Logger(fileName, LoggerName("aide"))
{}

Logger::Logger(const LoggerName& loggerName)
    : Logger(FileName("aide.log"), loggerName)
{}

Logger::Logger(const FileName& logFileName, const LoggerName& loggerName)
    : Logger(logFileName, loggerName, std::vector<spdlog::sink_ptr>())
{}

Logger::Logger(const FileName& logFileName, const LoggerName& loggerName,
               const std::vector<spdlog::sink_ptr>& additionalSinks)
{
    auto logSinks = createSinks(logFileName(), additionalSinks);

    const std::string commonLogPattern =
        "%b %d %H:%M:%S.%e [%8t] - %^%8l%$ - %20n - %v";
    m_logger = std::make_shared<spdlog::logger>(loggerName(), begin(logSinks),
                                                end(logSinks));
    m_logger->set_level(
        static_cast<spdlog::level::level_enum>(SPDLOG_ACTIVE_LEVEL));
    m_logger->set_pattern(commonLogPattern);

    auto macroLogSinks = createSinks(logFileName(), additionalSinks);
    m_macroLogger      = std::make_shared<spdlog::logger>(
        loggerName() + std::string("_macro"), begin(macroLogSinks),
        end(macroLogSinks));

    m_logger->trace("Create macro logger " + loggerName() + "_macro");
    m_macroLogger->set_level(
        static_cast<spdlog::level::level_enum>(SPDLOG_ACTIVE_LEVEL));
#ifdef NDEBUG
    m_macroLogger->set_pattern(commonLogPattern);
#else
    m_macroLogger->set_pattern(commonLogPattern + " - %@");
#endif
    registerLogger(m_logger);
    registerLogger(m_macroLogger);
}

void Logger::flush()
{
    m_logger->flush();
    m_macroLogger->flush();
}

void Logger::registerLogger(const std::shared_ptr<spdlog::logger>& logger)
{
    if (spdlog::get(logger->name()) != nullptr) { return; }
    try {
        spdlog::register_logger(logger);
    }
    catch (const spdlog::spdlog_ex& ex) {
        logger->info("Logger::Logger() - register logger failed {}: ",
                     ex.what());
    }
}
std::vector<spdlog::sink_ptr> Logger::createSinks(
    std::string logFileName,
    const std::vector<spdlog::sink_ptr>& additionalSinks)
{
    std::vector<spdlog::sink_ptr> sinks;
#ifndef NDEBUG
    if (!m_disableLoggingToConsole) {
        sinks.push_back(
            std::make_shared<spdlog::sinks::stdout_color_sink_mt>());
    }
#endif

    sinks.push_back(std::make_shared<spdlog::sinks::rotating_file_sink_mt>(
        std::move(logFileName), maxFileSizeInMB, maxNumberOfFiles));

    sinks.insert(sinks.end(), additionalSinks.begin(), additionalSinks.end());

    return sinks;
}

void Logger::doLogTrace(const std::string_view message) const
{
    m_logger->trace(message);
}

void Logger::doLogDebug(const std::string_view message) const
{
    m_logger->debug(message);
}

void Logger::doLogInfo(const std::string_view message) const
{
    m_logger->info(message);
}

void Logger::doLogWarn(const std::string_view message) const
{
    m_logger->warn(message);
}

void Logger::doLogError(const std::string_view message) const
{
    m_logger->error(message);
}

void Logger::doLogCritical(const std::string_view message) const
{
    m_logger->critical(message);
}

void Logger::setLevel(LogLevel level)
{
    switch (level) {
    case LogLevel::Trace:
        m_logger->set_level(spdlog::level::trace);
        m_macroLogger->set_level(spdlog::level::trace);
        break;
    case LogLevel::Debug:
        m_logger->set_level(spdlog::level::debug);
        m_macroLogger->set_level(spdlog::level::debug);
        break;
    case LogLevel::Info:
        m_logger->set_level(spdlog::level::info);
        m_macroLogger->set_level(spdlog::level::info);
        break;
    case LogLevel::Warn:
        m_logger->set_level(spdlog::level::warn);
        m_macroLogger->set_level(spdlog::level::warn);
        break;
    case LogLevel::Error:
        m_logger->set_level(spdlog::level::err);
        m_macroLogger->set_level(spdlog::level::err);
        break;
    case LogLevel::Critical:
        m_logger->set_level(spdlog::level::critical);
        m_macroLogger->set_level(spdlog::level::critical);
        break;
    case LogLevel::Off:
        m_logger->set_level(spdlog::level::off);
        m_macroLogger->set_level(spdlog::level::off);
    }
}

void Logger::disableLoggingToConsole()
{
    m_disableLoggingToConsole = true;
}

void Logger::enableLoggingToConsole()
{
    m_disableLoggingToConsole = false;
}
