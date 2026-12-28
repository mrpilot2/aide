#ifndef AIDE_CLOSE_CHECK_REGISTRY_INTERFACE_HPP
#define AIDE_CLOSE_CHECK_REGISTRY_INTERFACE_HPP

#include <cstdint>
#include <functional>

#include <QtGlobal>

namespace aide
{
    /// What a Close Check answers when the application is about to close.
    enum class CloseCheckAnswer : std::uint8_t
    {
        GoOn,
        StayOpen
    };

    /**
     * @brief A question aIDE asks before the application closes, for example
     * because of unsaved work.
     *
     * It may show its own modal dialog. It may save, but must not discard
     * data: a later Close Check or the exit confirmation can still keep the
     * application open. One that throws is logged and counts as
     * CloseCheckAnswer::GoOn.
     */
    using CloseCheck = std::function<CloseCheckAnswer()>;

    /**
     * @brief Identifies one Close Check registered with
     * CloseCheckRegistryInterface::registerCloseCheck(), to unregister it
     * again with CloseCheckRegistryInterface::unregisterCloseCheck().
     *
     * A default-constructed handle identifies no Close Check.
     */
    struct CloseCheckHandle
    {
        quint64 value{};

        bool operator==(const CloseCheckHandle& rhs) const = default;
    };

    /**
     * @brief The Close Checks that run when the user closes the main window
     * or quits the application. GUI thread only.
     */
    class CloseCheckRegistryInterface
    {
    public:
        virtual ~CloseCheckRegistryInterface() = default;

        /**
         * @brief Registers \p check. Close Checks run before aIDE's exit
         * confirmation, in the order Application::closeCheckRegistry() and
         * PluginContext::closeChecks() describe; the first one that answers
         * CloseCheckAnswer::StayOpen keeps the application open, and later
         * ones don't run.
         *
         * @return a handle for unregisterCloseCheck(); ignore it for a Close
         * Check that stays. An empty \p check is not registered: that is
         * logged and a default-constructed handle returned.
         */
        virtual CloseCheckHandle registerCloseCheck(CloseCheck check) = 0;

        /**
         * @brief Removes the Close Check that registerCloseCheck() returned
         * \p handle for. Also allowed while Close Checks run; a removed one
         * whose turn has not come is skipped.
         *
         * Logs it and returns false if there is no such Close Check.
         */
        virtual bool unregisterCloseCheck(CloseCheckHandle handle) = 0;
    };
} // namespace aide

#endif // AIDE_CLOSE_CHECK_REGISTRY_INTERFACE_HPP
