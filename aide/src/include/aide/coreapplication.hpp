#ifndef AIDE_CORE_APPLICATION_HPP
#define AIDE_CORE_APPLICATION_HPP

#include <string>

#include <QCoreApplication>

#include <aide/aidecoreapplication_export.h>
#include <aide/loggerinterface.hpp>

namespace aide
{
    /**
     * @brief The headless counterpart to aide::Application, for command-line
     * tools.
     *
     * Derived from QCoreApplication, so it needs no display and links
     * neither Qt Gui nor Qt Widgets. It wires only aIDE's logger: no
     * settings, no Plugins, no GUI.
     *
     * Set the organization and application name before constructing it,
     * otherwise the constructor throws std::runtime_error. The log file is
     * `<CacheLocation>/<applicationName>.log`, or in TempLocation if that
     * can't be created.
     *
     * Unlike aide::Application it doesn't log to the console by default, so
     * that log lines don't mix into the tool's output on stdout.
     */
    class AIDECOREAPPLICATION_EXPORT CoreApplication : public QCoreApplication
    {
    public:
        // NOLINTNEXTLINE
        explicit CoreApplication(int& argc, char* argv[]);

        [[nodiscard]] static aide::LoggerPtr logger();

        [[nodiscard]] static aide::LoggerPtr logger(
            const std::string& loggerName);

        /**
         * @brief Whether the loggers created from now on also log to stdout.
         *
         * Off after construction. Turn it on after constructing the
         * CoreApplication, for example for a `--verbose` option, and before
         * the first logger() call: loggers that already exist keep their
         * sinks. Only in debug builds; with NDEBUG defined nothing is logged
         * to the console.
         */
        static void enableLoggingToConsole();

        static void disableLoggingToConsole();
    };
} // namespace aide

#endif // AIDE_CORE_APPLICATION_HPP
