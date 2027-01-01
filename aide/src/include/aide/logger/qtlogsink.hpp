#ifndef AIDE_QT_LOG_SINK_HPP
#define AIDE_QT_LOG_SINK_HPP

#include <chrono>
#include <cstdint>
#include <memory>
#include <vector>

#include <QObject>
#include <QString>

#include <aide/logger/aidelogger_export.h>
#include <aide/loggerinterface.hpp>

namespace spdlog::sinks
{
    class sink;
} // namespace spdlog::sinks

namespace aide
{
    /**
     * @brief One log record as captured by QtLogSink.
     */
    struct LogRecord
    {
        // Increases by one with every record the sink receives, so a
        // records() snapshot and recordLogged() can be matched up.
        std::uint64_t sequence{0};
        LogLevel level{LogLevel::Info};
        std::chrono::system_clock::time_point timestamp;
        QString loggerName;
        QString message;
    };

    /**
     * @brief A thread-safe spdlog sink that makes log records available to
     * Qt code.
     *
     * Attach spdlogSink() to any spdlog logger. Every record the logger
     * writes is appended to a bounded ring buffer (the last Capacity
     * records, oldest dropped first) and then delivered through the
     * recordLogged() signal, which is always emitted on the thread this
     * object lives in (normally the GUI thread), whichever thread logged.
     */
    class AIDELOGGER_EXPORT QtLogSink : public QObject
    {
        Q_OBJECT

    public:
        static constexpr std::size_t Capacity{10'000};

        explicit QtLogSink(QObject* parent = nullptr);
        ~QtLogSink() override;

        QtLogSink(const QtLogSink&)            = delete;
        QtLogSink& operator=(const QtLogSink&) = delete;
        QtLogSink(QtLogSink&&)                 = delete;
        QtLogSink& operator=(QtLogSink&&)      = delete;

        // The spdlog side of this sink. It can be attached to any number of
        // loggers and outlives this object safely: after destruction it
        // drops records instead of delivering them.
        [[nodiscard]] std::shared_ptr<spdlog::sinks::sink> spdlogSink() const;

        // A snapshot of the buffered records, oldest first.
        [[nodiscard]] std::vector<LogRecord> records() const;

    signals:
        void recordLogged(const aide::LogRecord& record);

    private:
        class Backend;
        std::shared_ptr<Backend> m_backend;
    };
} // namespace aide

#endif // AIDE_QT_LOG_SINK_HPP
