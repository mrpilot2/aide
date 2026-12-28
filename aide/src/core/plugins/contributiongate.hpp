#ifndef AIDE_CONTRIBUTION_GATE_HPP
#define AIDE_CONTRIBUTION_GATE_HPP

#include <string>

#include <aide/aidecore_export.h>
#include <aide/hierarchicalid.hpp>
#include <aide/loggerinterface.hpp>

class QThread;

namespace aide::core
{
    /**
     * @brief Decides whether a Plugin may add or remove something through its
     * Plugin Context now, and logs an error naming the Plugin if not.
     *
     * Open from its creation until close(). Calls on other threads than the
     * one it was created on are refused.
     */
    class AIDECORE_EXPORT ContributionGate
    {
    public:
        /// @param pluginId must outlive this object.
        ContributionGate(const char* pluginId, LoggerPtr logger);

        /// Refuses everything from now on.
        void close();

        /// Whether the plugin may add something now.
        [[nodiscard]] bool canContribute() const;

        /// The same for something with the given ID, which must be the
        /// plugin's own (see isOwn()).
        [[nodiscard]] bool canContribute(const HierarchicalId& id) const;

        /// Whether to remove what the plugin says: not while or after the
        /// gate was closed, which is no error.
        [[nodiscard]] bool canRemove() const;

        /// Whether the call comes from the GUI thread.
        [[nodiscard]] bool isOnGuiThread() const;

        /// Whether the ID starts with the Plugin ID; logs an error if not.
        [[nodiscard]] bool isOwn(const HierarchicalId& id) const;

        /// Logs an error about the refused call of the plugin.
        void refuse(const std::string& why) const;

        [[nodiscard]] const char* pluginId() const;

        /// For what aIDE has to say about the plugin.
        [[nodiscard]] const LoggerPtr& logger() const;

    private:
        const char* m_pluginId;
        LoggerPtr m_logger;
        // The application uses plugins on the GUI thread only.
        const QThread* m_guiThread;
        bool m_open{true};
    };
} // namespace aide::core

#endif // AIDE_CONTRIBUTION_GATE_HPP
