#ifndef AIDE_PLUGIN_CLOSE_CHECKS_HPP
#define AIDE_PLUGIN_CLOSE_CHECKS_HPP

#include <cstdint>
#include <vector>

#include <aide/closecheckregistryinterface.hpp>
#include <aide/loggerinterface.hpp>

namespace aide::core
{
    class CloseCheckRegistry;
    class ContributionGate;

    /// Registers a Plugin's Close Checks, and removes them again.
    class PluginCloseChecks : public CloseCheckRegistryInterface
    {
    public:
        /// @param gate must outlive this object, like the registry.
        /// @param precedence of the Plugin's Close Checks, see
        /// CloseCheckRegistry::registerCloseCheck().
        /// @param pluginId must outlive this object and the Close Checks.
        /// @param logger for the Close Checks that throw.
        PluginCloseChecks(const ContributionGate& gate,
                          CloseCheckRegistry& registry,
                          std::uint64_t precedence, const char* pluginId,
                          LoggerPtr logger);

        /// Removes the Plugin's Close Checks. Close the gate before.
        void removeAll();

        CloseCheckHandle registerCloseCheck(CloseCheck check) override;

        bool unregisterCloseCheck(CloseCheckHandle handle) override;

    private:
        const ContributionGate& m_gate;
        CloseCheckRegistry& m_registry;
        std::uint64_t m_precedence;
        const char* m_pluginId;
        LoggerPtr m_logger;
        std::vector<CloseCheckHandle> m_handles;
    };
} // namespace aide::core

#endif // AIDE_PLUGIN_CLOSE_CHECKS_HPP
