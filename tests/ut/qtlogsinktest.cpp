#include <algorithm>
#include <chrono>
#include <memory>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include <QSignalSpy>
#include <QString>

#include <aide/logger/log_helper_macros.hpp>
#include <aide/logger/loggerfactory.hpp>
#include <aide/logger/qtlogsink.hpp>
#include <spdlog/logger.h>
#include <spdlog/sinks/sink.h>

using aide::LogLevel;
using aide::LogRecord;
using aide::QtLogSink;
using aide::core::LoggerFactory;

namespace
{
    std::shared_ptr<spdlog::logger> loggerWithSink(const std::string& name,
                                                   const QtLogSink& sink)
    {
        auto logger = std::make_shared<spdlog::logger>(name, sink.spdlogSink());
        logger->set_level(spdlog::level::trace);
        return logger;
    }
} // namespace

TEST_CASE("QtLogSink buffers records written through an spdlog logger",
          "[QtLogSink]")
{
    const QtLogSink sink;
    const auto logger = loggerWithSink("qt_sink_buffer_test", sink);

    const auto before = std::chrono::system_clock::now();
    logger->warn("disk {} is almost full", "C:");
    const auto after = std::chrono::system_clock::now();

    const auto records = sink.records();
    REQUIRE(records.size() == 1);

    const LogRecord& record = records.front();
    CHECK(record.level == LogLevel::Warn);
    CHECK(record.loggerName == QString("qt_sink_buffer_test"));
    CHECK(record.message == QString("disk C: is almost full"));
    CHECK(record.timestamp >= before);
    CHECK(record.timestamp <= after);
}

TEST_CASE("QtLogSink maps every spdlog level to its LogLevel", "[QtLogSink]")
{
    const std::vector<std::pair<spdlog::level::level_enum, LogLevel>> levels{
        {spdlog::level::trace, LogLevel::Trace},
        {spdlog::level::debug, LogLevel::Debug},
        {spdlog::level::info, LogLevel::Info},
        {spdlog::level::warn, LogLevel::Warn},
        {spdlog::level::err, LogLevel::Error},
        {spdlog::level::critical, LogLevel::Critical},
        {spdlog::level::off, LogLevel::Off}};

    const QtLogSink sink;
    const auto logger = loggerWithSink("qt_sink_level_test", sink);

    for (const auto& [spdlogLevel, logLevel] : levels) {
        logger->log(spdlogLevel, "message");
        CHECK(sink.records().back().level == logLevel);
    }
    CHECK(sink.records().size() == levels.size());
}

TEST_CASE("QtLogSink buffers the plain message whatever pattern is set",
          "[QtLogSink]")
{
    const QtLogSink sink;
    const auto logger = loggerWithSink("qt_sink_pattern_test", sink);

    // The logger hands its sinks a formatter, the sink takes a pattern.
    logger->set_pattern("[logger] %v");
    logger->info("first");
    sink.spdlogSink()->set_pattern("[sink] %v");
    logger->info("second");

    const auto records = sink.records();
    REQUIRE(records.size() == 2);
    CHECK(records.front().message == QString("first"));
    CHECK(records.back().message == QString("second"));
}

TEST_CASE("QtLogSink keeps its records when the logger is flushed",
          "[QtLogSink]")
{
    const QtLogSink sink;
    const auto logger = loggerWithSink("qt_sink_flush_test", sink);

    logger->info("kept");
    logger->flush();

    const auto records = sink.records();
    REQUIRE(records.size() == 1);
    CHECK(records.front().message == QString("kept"));
}

TEST_CASE("QtLogSink's spdlog side outlives it and still accepts records",
          "[QtLogSink]")
{
    auto sink         = std::make_unique<QtLogSink>();
    const auto logger = loggerWithSink("qt_sink_lifetime_test", *sink);

    sink.reset();

    CHECK_NOTHROW(logger->info("after the QtLogSink is gone"));
}

TEST_CASE("QtLogSink keeps only the last 10,000 records, dropping the oldest",
          "[QtLogSink]")
{
    constexpr int maxRecords{10'000};
    constexpr int overflow{5};

    const QtLogSink sink;
    const auto logger = loggerWithSink("qt_sink_cap_test", sink);

    for (int i = 0; i < maxRecords + overflow; ++i) {
        logger->info("record {}", i);
    }

    const auto records = sink.records();
    REQUIRE(records.size() == maxRecords);
    CHECK(records.front().message == QString("record 5"));
    CHECK(records.back().message == QString("record 10004"));
}

namespace
{
    void logErrorOnWorkerThread(const std::shared_ptr<spdlog::logger>& logger,
                                const std::string& message)
    {
        std::thread worker([&logger, &message] { logger->error(message); });
        worker.join();
    }
} // namespace

TEST_CASE(
    "QtLogSink buffers a record logged on a worker thread at once but "
    "does not signal it on that thread",
    "[QtLogSink]")
{
    const QtLogSink sink;
    const auto logger = loggerWithSink("qt_sink_thread_test", sink);

    const QSignalSpy spy(&sink, SIGNAL(recordLogged(aide::LogRecord)));

    logErrorOnWorkerThread(logger, "from the worker");

    // The signal waits for the GUI thread's event loop.
    CHECK(sink.records().size() == 1);
    CHECK(spy.empty());
}

TEST_CASE(
    "QtLogSink delivers a record logged on a worker thread to the GUI "
    "thread through a queued signal",
    "[QtLogSink]")
{
    const QtLogSink sink;
    const auto logger = loggerWithSink("qt_sink_thread_test", sink);

    QSignalSpy spy(&sink, SIGNAL(recordLogged(aide::LogRecord)));

    logErrorOnWorkerThread(logger, "from the worker");

    REQUIRE(spy.wait());
    REQUIRE(spy.count() == 1);
    const auto record = spy.front().front().value<LogRecord>();
    CHECK(record.level == LogLevel::Error);
    CHECK(record.loggerName == QString("qt_sink_thread_test"));
    CHECK(record.message == QString("from the worker"));
}

TEST_CASE(
    "QtLogSink numbers its records so a snapshot and the signal can be "
    "matched up",
    "[QtLogSink]")
{
    const QtLogSink sink;
    const auto logger = loggerWithSink("qt_sink_sequence_test", sink);

    QSignalSpy spy(&sink, SIGNAL(recordLogged(aide::LogRecord)));

    logger->info("first");
    logger->info("second");

    // Both are buffered while their signals are still pending.
    const auto records = sink.records();
    REQUIRE(records.size() == 2);
    CHECK(records.back().sequence == records.front().sequence + 1);

    REQUIRE(spy.wait());
    REQUIRE(spy.count() == 2);
    CHECK(spy.front().front().value<LogRecord>().sequence ==
          records.front().sequence);
    CHECK(spy.back().front().value<LogRecord>().sequence ==
          records.back().sequence);
}

namespace
{
    bool containsRecord(const QtLogSink& sink, const QString& loggerName,
                        const QString& message)
    {
        const auto records = sink.records();
        return std::ranges::any_of(records, [&](const LogRecord& record) {
            return record.loggerName == loggerName && record.message == message;
        });
    }
} // namespace

TEST_CASE(
    "aIDE's application logger records into the factory's QtLogSink "
    "from its creation on",
    "[QtLogSink]")
{
    // LoggerFactory logs where it writes the log file as soon as it creates
    // the application logger: that startup record must already be buffered.
    const auto logger = LoggerFactory::createLogger();

    const auto logFile = LoggerFactory::logFilePath();
    REQUIRE(logFile.has_value());
    CHECK(containsRecord(
        LoggerFactory::logSink(), "aide",
        QString::fromStdString("Configured logger to log to file " +
                               logFile.value_or(""))));
}

TEST_CASE(
    "Every logger LoggerFactory creates records into the factory's "
    "QtLogSink, through both the interface and the macros",
    "[QtLogSink]")
{
    const auto logger = LoggerFactory::createLogger("qt_sink_factory_test");

    logger->info("through the interface");
    AIDE_CUSTOM_LOG_INFO("qt_sink_factory_test_macro", "through the macros");

    CHECK(containsRecord(LoggerFactory::logSink(), "qt_sink_factory_test",
                         "through the interface"));
    CHECK(containsRecord(LoggerFactory::logSink(), "qt_sink_factory_test_macro",
                         "through the macros"));
}
