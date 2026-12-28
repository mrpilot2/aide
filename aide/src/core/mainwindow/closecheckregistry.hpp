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

        /// Registers \p check with the precedence 0.
        CloseCheckHandle registerCloseCheck(CloseCheck check) override;

        /**
         * @brief Registers \p check to run before the Close Checks with a
         * lower \p precedence, and after those with the same or a higher one.
         *
         * The client's have the precedence 0, a Plugin's a higher one.
         */
        CloseCheckHandle registerCloseCheck(CloseCheck check,
                                            std::uint64_t precedence);

        bool unregisterCloseCheck(CloseCheckHandle handle) override;

        /// Runs the Close Checks in order until one answers StayOpen; false
        /// if one did.
        [[nodiscard]] bool runCloseChecks() const;

    private:
        struct Entry
        {
            CloseCheckHandle handle;
            std::uint64_t precedence;
            // Shared, so that running a copy of the list keeps the state a
            // check holds.
            std::shared_ptr<const CloseCheck> check;
        };

        [[nodiscard]] bool isRegistered(CloseCheckHandle handle) const;

        [[nodiscard]] CloseCheckAnswer ask(const Entry& entry) const;

        LoggerPtr m_logger;
        std::vector<Entry> m_entries;
        quint64 m_nextHandle{1};
    };
} // namespace aide::core

#endif // AIDE_CLOSE_CHECK_REGISTRY_HPP
