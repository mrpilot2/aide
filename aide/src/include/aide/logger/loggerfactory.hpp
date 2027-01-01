

#ifndef AIDE_LOGGER_FACTORY_HPP
#define AIDE_LOGGER_FACTORY_HPP

#include <map>
#include <optional>
#include <string>

#include <aide/logger/aidelogger_export.h>
#include <aide/loggerinterface.hpp>

class QString;

namespace aide
{
    class QtLogSink;
} // namespace aide

namespace aide::core
{
    class AIDELOGGER_EXPORT LoggerFactory
    {
    public:
        static LoggerPtr createLogger();

        // The same name gives the same logger. Can be called on any thread.
        static LoggerPtr createLogger(const std::string& loggerName);

        // Returns the resolved, absolute log file path currently in use, or
        // an absent value if no writable location could be resolved.
        static std::optional<std::string> logFilePath();

        // The process-wide QtLogSink attached to every logger this factory
        // creates, aIDE's application logger included, so it holds records
        // from startup on. It lives in the thread that first calls this or
        // creates a logger (the GUI thread in an aIDE application).
        static QtLogSink& logSink();

        // Whether the loggers created from now on also log to the console
        // (stdout). Loggers that already exist keep their sinks. Debug
        // builds only: builds with NDEBUG defined never log to the console.
        // On by default.
        static void disableLoggingToConsole();
        static void enableLoggingToConsole();

    private:
        static LoggerPtr setupLogger(const std::string& loggerName);

        // Shared cache-location-then-temp-location fallback resolution,
        // used by both logger construction and logFilePath() so they can
        // never disagree.
        static std::optional<std::string> resolveLogFilePath();

        static bool tryToCreateLogLocationIfItDoesNotExist(
            const QString& logLocation);

        static std::map<std::string, LoggerPtr>& getLoggers();
    };
} // namespace aide::core

#endif // AIDE_LOGGER_FACTORY_HPP
