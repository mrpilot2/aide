#ifndef AIDE_APPEARANCE_BATCH_HPP
#define AIDE_APPEARANCE_BATCH_HPP

#include <aide/aidecore_export.h>

namespace aide
{
    class AppearanceManager;

    /**
     * @brief Applies the appearance once for several changes made while the
     * batch exists.
     *
     * Adding or removing a Client Token or style sheet, or removing the
     * active Theme, re-applies the active Theme. Inside a batch that happens
     * once, when the outermost batch is destroyed, and not at all if nothing
     * changed. Until then color(), metric(), colorScheme() and the application
     * style sheet keep their previous values.
     *
     * AppearanceManager::applyAppearance() still applies at once, and so does
     * registering the user's saved Theme. The manager must outlive the batch.
     */
    class AIDECORE_EXPORT AppearanceBatch
    {
    public:
        explicit AppearanceBatch(AppearanceManager& manager);
        ~AppearanceBatch();

        AppearanceBatch(const AppearanceBatch&)            = delete;
        AppearanceBatch& operator=(const AppearanceBatch&) = delete;
        AppearanceBatch(AppearanceBatch&&)                 = delete;
        AppearanceBatch& operator=(AppearanceBatch&&)      = delete;

    private:
        AppearanceManager& m_manager;
    };
} // namespace aide

#endif // AIDE_APPEARANCE_BATCH_HPP
