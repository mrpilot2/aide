#ifndef AIDE_DEMO_SETTINGS_PAGE_HPP
#define AIDE_DEMO_SETTINGS_PAGE_HPP

#include <QTimer>

#include <aide/hierarchicalid.hpp>
#include <aide/settings/settingspage.hpp>

namespace aide
{
    class SettingsInterface;
} // namespace aide

namespace Ui
{
    class DemoSettingsPage;
} // namespace Ui

class DemoSettingsPage
    : public QObject
    , public aide::core::SettingsPage
{
    Q_OBJECT
public:
    DemoSettingsPage(aide::HierarchicalId group,
                     std::shared_ptr<aide::SettingsInterface> settings);

    ~DemoSettingsPage() override;

    DemoSettingsPage(const DemoSettingsPage&)            = delete;
    DemoSettingsPage& operator=(const DemoSettingsPage&) = delete;
    DemoSettingsPage(DemoSettingsPage&&)                 = delete;
    DemoSettingsPage& operator=(DemoSettingsPage&&)      = delete;

    [[nodiscard]] QWidget* widget() override;

    [[nodiscard]] bool isModified() const override;

    [[nodiscard]] QStringList groupTitles() const override;

    /// `demo-settings`: the demo's own Help Topic for its example pages.
    [[nodiscard]] aide::HelpTopicId helpTopicId() const override;

    void reset() override;

    void apply() override;

private slots:

    void insertIntoTableWidget();

private:
    void createWidget();

    std::unique_ptr<Ui::DemoSettingsPage> m_ui;

    std::shared_ptr<aide::SettingsInterface> m_settings;

    std::unique_ptr<QTimer> m_tableInsertTimer;
    QWidget* m_widget{nullptr};
};

#endif // AIDE_DEMO_SETTINGS_PAGE_HPP
