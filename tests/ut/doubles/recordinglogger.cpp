#include "recordinglogger.hpp"

#include <algorithm>

using aide::LogLevel;
using aide::test::RecordingLogger;

const std::vector<RecordingLogger::Line>& RecordingLogger::lines() const
{
    return m_lines;
}

bool RecordingLogger::hasWarning() const
{
    return std::ranges::any_of(
        m_lines, [](const Line& line) { return line.level == LogLevel::Warn; });
}

bool RecordingLogger::hasDebugMentioning(std::string_view text) const
{
    return hasLineMentioning(LogLevel::Debug, text);
}

bool RecordingLogger::hasInfoMentioning(std::string_view text) const
{
    return hasLineMentioning(LogLevel::Info, text);
}

bool RecordingLogger::hasWarningMentioning(std::string_view text) const
{
    return hasLineMentioning(LogLevel::Warn, text);
}

bool RecordingLogger::hasErrorMentioning(std::string_view text) const
{
    return hasLineMentioning(LogLevel::Error, text);
}

bool RecordingLogger::hasLineMentioning(LogLevel level,
                                        std::string_view text) const
{
    return std::ranges::any_of(m_lines, [level, text](const Line& line) {
        return line.level == level &&
               line.message.find(text) != std::string::npos;
    });
}

void RecordingLogger::flush() {}

void RecordingLogger::setLevel([[maybe_unused]] LogLevel level) {}

void RecordingLogger::doLogTrace(std::string_view message) const
{
    record(LogLevel::Trace, message);
}

void RecordingLogger::doLogDebug(std::string_view message) const
{
    record(LogLevel::Debug, message);
}

void RecordingLogger::doLogInfo(std::string_view message) const
{
    record(LogLevel::Info, message);
}

void RecordingLogger::doLogWarn(std::string_view message) const
{
    record(LogLevel::Warn, message);
}

void RecordingLogger::doLogError(std::string_view message) const
{
    record(LogLevel::Error, message);
}

void RecordingLogger::doLogCritical(std::string_view message) const
{
    record(LogLevel::Critical, message);
}

void RecordingLogger::record(LogLevel level, std::string_view message) const
{
    m_lines.push_back({.level = level, .message = std::string(message)});
}
