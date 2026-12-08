#ifndef AIDE_DEFERRED_SAVE_HPP
#define AIDE_DEFERRED_SAVE_HPP

#include <chrono>
#include <functional>

#include <QTimer>

namespace aide::core
{
    /**
     * @brief Runs a save a short while after the last request, so a burst
     * of changes (a drag, a window resize) is written once and a crash loses
     * at most that short while.
     *
     * A save still pending when the application quits runs then. The owner
     * calls flush() before it goes away, while what the save reads still
     * exists.
     */
    class DeferredSave
    {
    public:
        using Save = std::function<void()>;

        static constexpr std::chrono::milliseconds DEFAULT_DELAY{500};

        explicit DeferredSave(Save save,
                              std::chrono::milliseconds delay = DEFAULT_DELAY);

        /// Asks for a save; a request while one is pending postpones it.
        void request();

        /// Runs a pending save now; does nothing if none is pending.
        void flush();

        [[nodiscard]] bool isPending() const;

    private:
        Save m_save;
        QTimer m_timer;
    };
} // namespace aide::core

#endif // AIDE_DEFERRED_SAVE_HPP
