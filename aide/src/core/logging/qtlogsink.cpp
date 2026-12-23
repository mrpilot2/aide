#include <deque>
#include <memory>
#include <mutex>
#include <vector>

#include <aide/logger/qtlogsink.hpp>
#include <spdlog/sinks/sink.h>

using aide::LogLevel;
using aide::LogRecord;
using aide::QtLogSink;

namespace
{
    LogLevel toLogLevel(spdlog::level::level_enum level)
    {
        switch (level) {
        case spdlog::level::trace:
            return LogLevel::Trace;
        case spdlog::level::debug:
            return LogLevel::Debug;
        case spdlog::level::info:
            return LogLevel::Info;
        case spdlog::level::warn:
            return LogLevel::Warn;
        case spdlog::level::err:
            return LogLevel::Error;
        case spdlog::level::critical:
            return LogLevel::Critical;
        case spdlog::level::off:
        case spdlog::level::n_levels:
            break;
        }
        return LogLevel::Off;
    }

    QString toQString(spdlog::string_view_t text)
    {
        return QString::fromUtf8(text.data(),
                                 static_cast<qsizetype>(text.size()));
    }
} // namespace

// The spdlog side. Loggers keep it alive through their sink vectors, possibly
// longer than the QtLogSink that created it (spdlog's registry lives until
// static destruction), so it reaches its owner only through a pointer that
// the owner clears, under the same mutex, before it is destroyed.
class QtLogSink::Backend : public spdlog::sinks::sink
{
public:
    explicit Backend(QtLogSink* owner)
        : m_owner{owner}
    {}

    void detach()
    {
        const std::scoped_lock lock(m_mutex);
        m_owner = nullptr;
    }

    void log(const spdlog::details::log_msg& msg) override
    {
        LogRecord record{.level      = toLogLevel(msg.level),
                         .timestamp  = msg.time,
                         .loggerName = toQString(msg.logger_name),
                         .message    = toQString(msg.payload)};

        const std::scoped_lock lock(m_mutex);
        record.sequence = m_nextSequence++;
        if (m_records.size() == QtLogSink::Capacity) { m_records.pop_front(); }
        m_records.push_back(record);

        if (m_owner == nullptr) { return; }

        // Always queued, even when logging on the owner's thread: spdlog
        // holds its own locks here, and slots must never run inside them.
        // The owner is the context object, so Qt drops the call if the owner
        // is destroyed before its event loop gets to it.
        QtLogSink* owner = m_owner;
        QMetaObject::invokeMethod(
            owner, [owner, record] { emit owner->recordLogged(record); },
            Qt::QueuedConnection);
    }

    void flush() override {}
    void set_pattern(const std::string& /*pattern*/) override {}
    void set_formatter(
        std::unique_ptr<spdlog::formatter> /*sink_formatter*/) override
    {}

    std::vector<LogRecord> records() const
    {
        const std::scoped_lock lock(m_mutex);
        return {m_records.begin(), m_records.end()};
    }

private:
    mutable std::mutex m_mutex;
    std::deque<LogRecord> m_records;
    std::uint64_t m_nextSequence{0};
    QtLogSink* m_owner;
};

QtLogSink::QtLogSink(QObject* parent)
    : QObject(parent)
    , m_backend{std::make_shared<Backend>(this)}
{}

QtLogSink::~QtLogSink()
{
    m_backend->detach();
}

std::shared_ptr<spdlog::sinks::sink> QtLogSink::spdlogSink() const
{
    return m_backend;
}

std::vector<LogRecord> QtLogSink::records() const
{
    return m_backend->records();
}
