#ifndef AIDE_MOCK_SETTINGS_PAGE_HPP
#define AIDE_MOCK_SETTINGS_PAGE_HPP

#include <functional>
#include <optional>

#include <aide/settings/settingspage.hpp>

class QString;

namespace aide
{
    class HierarchicalId;
} // namespace aide

namespace aide::test
{
    class MockSettingsPage : public aide::core::SettingsPage
    {
    public:
        MockSettingsPage();
        explicit MockSettingsPage(const HierarchicalId& group);
        MockSettingsPage(const HierarchicalId& group,
                         const QString& searchableText);

        ~MockSettingsPage() override;

        MockSettingsPage(const MockSettingsPage&)            = delete;
        MockSettingsPage& operator=(const MockSettingsPage&) = delete;
        MockSettingsPage(MockSettingsPage&&)                 = delete;
        MockSettingsPage& operator=(MockSettingsPage&&)      = delete;

        QWidget* widget() override;

        void simulateModified(bool modified);

        [[nodiscard]] bool isModified() const override;

        void setGroupTitles(QStringList titles);

        [[nodiscard]] QStringList groupTitles() const override;

        void setHelpTopicId(HelpTopicId id);

        [[nodiscard]] HelpTopicId helpTopicId() const override;

        void reset() override;

        [[nodiscard]] bool wasResetCalled() const;

        void clearResetWasCalled();

        [[nodiscard]] uint16_t numberOfTimesResetWasCalled() const;

        void apply() override;

        [[nodiscard]] bool wasApplyCalled() const;

        // Runs \p hook at the end of each apply(), e.g. to remove pages
        // while Apply runs.
        void setApplyHook(std::function<void()> hook);

    private:
        std::shared_ptr<QWidget> mockWidget;

        bool pageIsModified{false};

        bool applyWasCalled{false};

        bool resetWasCalled{false};

        uint16_t resetCounter{0};

        std::optional<QStringList> overriddenGroupTitles;

        std::optional<HelpTopicId> declaredHelpTopicId;

        std::function<void()> applyHook;
    };
} // namespace aide::test

#endif // AIDE_MOCK_SETTINGS_PAGE_HPP
