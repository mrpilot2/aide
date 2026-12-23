#ifndef AIDE_PLUGIN_EVENTS_HPP
#define AIDE_PLUGIN_EVENTS_HPP

#include <QByteArray>
#include <QList>
#include <QtEnvironmentVariables>

namespace aide::test
{
    // What the test plugins did, for the test to read. Kept in an environment
    // variable, which the test binary and the plugin libraries share on every
    // platform and which outlives the Application.
    inline constexpr const char* PLUGIN_EVENTS{"AIDE_TEST_PLUGIN_EVENTS"};

    inline void recordPluginEvent(const QByteArray& event)
    {
        qputenv(PLUGIN_EVENTS, qgetenv(PLUGIN_EVENTS) + event + ';');
    }

    /// Returns the events recorded so far, and forgets them.
    inline QList<QByteArray> takePluginEvents()
    {
        auto events = qgetenv(PLUGIN_EVENTS).split(';');
        events.removeLast();
        qunsetenv(PLUGIN_EVENTS);
        return events;
    }
} // namespace aide::test

#endif // AIDE_PLUGIN_EVENTS_HPP
