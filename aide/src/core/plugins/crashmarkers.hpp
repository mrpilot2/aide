#ifndef AIDE_CRASH_MARKERS_HPP
#define AIDE_CRASH_MARKERS_HPP

#include <memory>
#include <optional>
#include <vector>

#include <QDateTime>
#include <QString>
#include <QVersionNumber>
#include <QtGlobal>

#include <aide/crashsuspect.hpp>
#include <aide/loggerinterface.hpp>
#include <aide/pluginid.hpp>

class QLockFile;

namespace aide
{
    class PluginDescriptor;
} // namespace aide

namespace aide::core
{
    /// What a marker file says: the call into a Plugin's code that aIDE was
    /// making.
    struct CrashMarker
    {
        PluginId id;
        QVersionNumber version;
        PluginEntryPoint entryPoint{PluginEntryPoint::Start};
        /// In UTC.
        QDateTime time;
    };

    /**
     * @brief The marker files of the running process, and those that crashed
     * processes left behind.
     *
     * While aIDE calls into a Plugin's code, `<directory>/<pid>.json` names
     * the Plugin, its version, the entry point and the time, as one JSON
     * object: `{"pluginId": "com.acme.charts", "version": "1.2.0",
     * "entryPoint": "start", "time": "2026-12-30T10:00:00.000Z"}`, with the
     * entry points "load", "start", "cannotStopReason" and "stop". It is
     * removed when the call returns. From the first call on, the process
     * holds `<directory>/<pid>.lock` with a QLockFile until the CrashMarkers
     * are destroyed, at a clean exit.
     *
     * A marker whose lock no running process holds is stale: its process
     * ended during the call, it crashed or was killed. The Crash Reporter
     * reads the marker of the process that crashed to name the Crash Suspect,
     * but leaves it to the next start of the application.
     */
    class CrashMarkers
    {
    public:
        /// Marks the call into plugin code until it is destroyed.
        class [[nodiscard]] Scope
        {
        public:
            Scope(const Scope&)            = delete;
            Scope& operator=(const Scope&) = delete;
            Scope(Scope&& other) noexcept;
            Scope& operator=(Scope&&) = delete;
            ~Scope();

        private:
            friend class CrashMarkers;
            explicit Scope(CrashMarkers* markers);

            CrashMarkers* m_markers;
        };

        /// @param directory where the marker files are; created when the
        /// first marker is written.
        /// @param pid the process the markers of this object belong to; the
        /// running one, except in tests.
        CrashMarkers(QString directory, LoggerPtr logger,
                     qint64 pid = currentPid());

        /// Removes the files of the process: a clean exit.
        ~CrashMarkers();

        CrashMarkers(const CrashMarkers&)            = delete;
        CrashMarkers& operator=(const CrashMarkers&) = delete;
        CrashMarkers(CrashMarkers&&)                 = delete;
        CrashMarkers& operator=(CrashMarkers&&)      = delete;

        /// `<AppLocalDataLocation>/plugin-markers`.
        [[nodiscard]] static QString defaultDirectory();

        /// The path of the marker file of the process @p pid in
        /// @p directory.
        [[nodiscard]] static QString markerPath(const QString& directory,
                                                qint64 pid);

        /// Reads a marker file; nothing if it is missing or unusable.
        [[nodiscard]] static std::optional<CrashMarker> read(
            const QString& path);

        [[nodiscard]] const QString& directory() const;

        /// Writes the marker for a call into the Plugin's code. Calls may
        /// nest: when the inner one returns, the marker names the outer one
        /// again.
        [[nodiscard]] Scope enter(const PluginDescriptor& plugin,
                                  PluginEntryPoint entryPoint);

        /// Deletes the stale markers and returns the usable ones, oldest
        /// first. Leaves the markers of running processes alone.
        [[nodiscard]] std::vector<CrashMarker> takeStale();

    private:
        [[nodiscard]] static qint64 currentPid();

        void leave();
        // Writes the innermost call, or removes the marker if there is none.
        void update();
        void lock();
        [[nodiscard]] bool write(const CrashMarker& marker) const;
        [[nodiscard]] QString lockPath(qint64 pid) const;

        QString m_directory;
        LoggerPtr m_logger;
        qint64 m_pid{0};
        std::unique_ptr<QLockFile> m_lock;
        std::vector<CrashMarker> m_calls;
        bool m_warned{false};
    };
} // namespace aide::core

#endif // AIDE_CRASH_MARKERS_HPP
