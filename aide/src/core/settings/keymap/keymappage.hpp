
#ifndef AIDE_KEYMAP_PAGE_HPP
#define AIDE_KEYMAP_PAGE_HPP

#include <aide/actionregistryinterface.hpp>
#include <aide/settings/settingspage.hpp>

#include "keymapcontroller.hpp"
#include "keymappagewidgetinterface.hpp"

namespace aide::core
{
    class KeymapPage : public SettingsPage
    {
    public:
        explicit KeymapPage(const ActionRegistryInterfacePtr& registry,
                            KeyMapPageWidgetInterface* widget);

        QWidget* widget() override;
        [[nodiscard]] bool isModified() const override;
        [[nodiscard]] QStringList groupTitles() const override;
        [[nodiscard]] HelpTopicId helpTopicId() const override;
        void reset() override;
        void apply() override;

        [[nodiscard]] KeyMapPageWidgetInterface* keyMapWidget() const;

        [[nodiscard]] const std::shared_ptr<KeyMapTreeModel>& getTreeModel()
            const;

    private:
        KeyMapPageWidgetInterface* m_widget;

        KeymapController m_controller;
    };
} // namespace aide::core

#endif // AIDE_KEYMAP_PAGE_HPP
