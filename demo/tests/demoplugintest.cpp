// The demo's Sample and Sample Companion plugins on the real Plugins page of
// the Settings dialog: what a user sees when a change needs a restart.
#include <algorithm>

#include <catch2/catch_test_macros.hpp>

#include <QAbstractButton>
#include <QAbstractItemModel>
#include <QApplication>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QStringList>
#include <QTimer>
#include <QTreeView>
#include <QWidget>

#include <aide/gui/widgets/banner.hpp>
#include <aide/helptopicid.hpp>
#include <aide/pluginid.hpp>
#include <aide/pluginlistinterface.hpp>
#include <aide/pluginrecord.hpp>
#include <aide/settings/settingspage.hpp>
#include <aide/settings/settingspageregistry.hpp>

#include "demoapplication.hpp"
#include "storedsettingsguard.hpp"

using aide::PluginId;
using aide::PluginState;
using demo::test::DemoApplication;

#ifdef AIDE_DEMO_PLUGINS
namespace
{
    // Answers every message box the page opens with its default button,
    // or OK, and records the texts.
    class MessageBoxAnswerer
    {
    public:
        MessageBoxAnswerer()
        {
            constexpr int pollInterval{10};
            m_timer.setInterval(pollInterval);
            QObject::connect(&m_timer, &QTimer::timeout, &m_timer,
                             [this] { answer(); });
            m_timer.start();
        }

        [[nodiscard]] const QStringList& texts() const { return m_texts; }

    private:
        void answer()
        {
            auto* box =
                qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
            if (box == nullptr) { return; }
            m_texts << box->text();
            QAbstractButton* button = box->defaultButton();
            if (button == nullptr) { button = box->button(QMessageBox::Ok); }
            if (button != nullptr) { button->click(); }
        }

        QTimer m_timer;
        QStringList m_texts;
    };

    aide::core::SettingsPage& pluginsPage(const DemoApplication& demo)
    {
        const auto& pages = demo.app.settingsPageRegistry().settingsPages();
        const auto page =
            std::ranges::find_if(pages, [](const auto& candidate) {
                return candidate->helpTopicId() == aide::HelpTopicId{"plugins"};
            });
        REQUIRE(page != pages.end());
        return **page;
    }

    // Clicks the check box of the plugin named @p name on the page.
    void setChecked(QWidget& page, const QString& name, bool checked)
    {
        const auto* tree = page.findChild<QTreeView*>();
        REQUIRE(tree != nullptr);
        auto* model = tree->model();
        const auto rows =
            model->match(model->index(0, 0), Qt::DisplayRole, name, 1,
                         Qt::MatchExactly | Qt::MatchRecursive);
        REQUIRE(rows.size() == 1);
        static_cast<void>(model->setData(rows.first(),
                                         checked ? Qt::Checked : Qt::Unchecked,
                                         Qt::CheckStateRole));
    }

    QStringList bannerTexts(const QWidget& page)
    {
        QStringList texts;
        for (const auto* banner : page.findChildren<aide::widgets::Banner*>()) {
            for (const auto* label : banner->findChildren<QLabel*>()) {
                if (!label->text().isEmpty()) { texts << label->text(); }
            }
        }
        return texts;
    }

    PluginState stateOf(const DemoApplication& demo, const char* id)
    {
        const auto record = demo.app.plugins().plugin(PluginId{id});
        REQUIRE(record.has_value());
        // NOLINTNEXTLINE(bugprone-unchecked-optional-access)
        return record->state;
    }
} // namespace

TEST_CASE("Demo runs Sample and its Companion", "[Application][Plugins]")
{
    const DemoApplication demo;

    REQUIRE(stateOf(demo, "org.aide.demo.sample") == PluginState::Running);
    REQUIRE(stateOf(demo, "org.aide.demo.sample-companion") ==
            PluginState::Running);
}

TEST_CASE("Disabling Sample in the demo stops nothing until a restart",
          "[Application][Plugins]")
{
    // The choice the page saves is gone after the test.
    const aide::test::StoredSettingsGuard storedSettings;
    const DemoApplication demo;
    auto& page   = pluginsPage(demo);
    auto& widget = *page.widget();
    const MessageBoxAnswerer answerer;

    setChecked(widget, "Sample", false);
    REQUIRE(answerer.texts() ==
            QStringList{"Disabling Sample also stops Sample Companion."});

    page.apply();

    REQUIRE(answerer.texts().size() == 2);
    REQUIRE(answerer.texts().last().contains(
        "Sample Companion starts and stops only with the application"));
    REQUIRE(bannerTexts(widget) ==
            QStringList{"Restart the application to apply the changes to: "
                        "Sample, Sample Companion"});
    REQUIRE(stateOf(demo, "org.aide.demo.sample") == PluginState::Running);
    REQUIRE(stateOf(demo, "org.aide.demo.sample-companion") ==
            PluginState::Running);
}
#endif
