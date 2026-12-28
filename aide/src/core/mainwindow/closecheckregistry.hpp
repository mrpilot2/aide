#ifndef AIDE_CLOSE_CHECK_REGISTRY_HPP
#define AIDE_CLOSE_CHECK_REGISTRY_HPP

#include <cstdint>
#include <memory>
#include <vector>

#include <aide/closecheckregistryinterface.hpp>
#include <aide/loggerinterface.hpp>

namespace aide::core
{
    class CloseCheckRegistry : public CloseCheckRegistryInterface
    {
    public:
        explicit CloseCheckRegistry(LoggerPtr logger);

        /// Registers a Close Check of the client, with the precedence 0.
        CloseCheckHandle registerCloseCheck(CloseCheck check) override;

        /**
         * @brief Registers \p check to run before the Close Checks with a
         * lower \p precedence, and after those with the same or a higher one.
         *
         * The client's Close Checks have the precedence 0, a Plugin's a
         * higher one.
         * @param pluginId of the Plugin that registers it, to name it in the
         * log; must outlive the Close Check.
         */
        CloseCheckHandle registerCloseCheck(CloseCheck check,
                                            std::uint64_t precedence,
                                            const char* pluginId);

        bool unregisterCloseCheck(CloseCheckHandle handle) override;

        /// Runs the Close Checks in order until one answers StayOpen; false
        /// if one did.
        [[nodiscard]] bool runCloseChecks() const;

        [[nodiscard]] bool isRegistered(CloseCheckHandle handle) const;

    private:
        struct Entry
        {
            CloseCheckHandle handle;
            std::uint64_t precedence{};
            // Null for the client's.
            const char* pluginId{};
            // Shared, so that running a copy of the list keeps the state a
            // check holds.
            std::shared_ptr<const CloseCheck> check;
        };

        [[nodiscard]] CloseCheckAnswer ask(const Entry& entry) const;

        LoggerPtr m_logger;
        std::vector<Entry> m_entries;
        quint64 m_nextHandle{1};
    };
} // namespace aide::core

#endif // AIDE_CLOSE_CHECK_REGISTRY_HPP
