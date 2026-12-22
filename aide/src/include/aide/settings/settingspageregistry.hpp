#ifndef AIDE_SETTINGS_PAGE_REGISTRY_HPP
#define AIDE_SETTINGS_PAGE_REGISTRY_HPP

#include <vector>

#include <QObject>

#include <aide/aidecore_export.h>
#include <aide/settings/settingspage.hpp>

namespace aide
{
    class HierarchicalId;
} // namespace aide

namespace aide::core
{
    using SettingsPageList = std::vector<SettingsPagePtr>;

    class AIDECORE_EXPORT SettingsPageRegistry : public QObject
    {
        Q_OBJECT

    public:
        SettingsPageRegistry()                                       = default;
        ~SettingsPageRegistry() override                             = default;
        SettingsPageRegistry(const SettingsPageRegistry&)            = delete;
        SettingsPageRegistry& operator=(const SettingsPageRegistry&) = delete;
        SettingsPageRegistry(SettingsPageRegistry&&)                 = delete;
        SettingsPageRegistry& operator=(SettingsPageRegistry&&)      = delete;

        /**
         * @brief Adds \p page; an open Settings dialog shows it at once.
         *
         * Throws std::invalid_argument if a page with the same group is
         * already registered.
         */
        void addPage(SettingsPagePtr page);

        /**
         * @brief Removes the page registered for \p group.
         *
         * An open Settings dialog drops the page from its tree at once; if it
         * was selected, a neighbouring page is selected instead. Returns false
         * if no page is registered for \p group.
         */
        bool removePage(const HierarchicalId& group);

        [[nodiscard]] const SettingsPageList& settingsPages() const;

    signals:
        void pageAdded(aide::core::SettingsPagePtr page);

        void pageRemoved(aide::core::SettingsPagePtr page);

    private:
        SettingsPageList m_settingsPages;
    };
} // namespace aide::core

#endif // AIDE_SETTINGS_PAGE_REGISTRY_HPP
