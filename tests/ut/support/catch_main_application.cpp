#define CATCH_CONFIG_RUNNER
#include <array>

#include <catch2/catch_session.hpp>
#include <catch2/reporters/catch_reporter_event_listener.hpp>
#include <catch2/reporters/catch_reporter_registrars.hpp>

#include <QSettings>
#include <QtGlobal>

#include <aide/aidesettingsprovider.hpp>

#include "mocksettings.hpp"
#include "offscreenmessagefilter.hpp"
#include "settingssandbox.hpp"

namespace
{
    // aIDE saves the window and Tool Window state while it runs, so every
    // [Application] test would start from the state the one before it left.
    // Each test starts without it instead, as on a first start.
    class StoredWindowStateReset : public Catch::EventListenerBase
    {
    public:
        using Catch::EventListenerBase::EventListenerBase;

        void testCaseStarting(const Catch::TestCaseInfo& /*info*/) override
        {
            constexpr std::array keys{"Geometry/MainWindow", "State/MainWindow",
                                      "State/ToolWindows"};
            const auto settings = aide::test::SettingsSandbox::openSettings(
                "aide_company", "aide_test_unversionable");
            for (const auto* key : keys) {
                settings->remove(key);
            }
        }
    };
} // namespace

// cppcheck-suppress unknownMacro
CATCH_REGISTER_LISTENER(StoredWindowStateReset)

int main(int argc, char* argv[])
{
    // See catch_main.cpp: default to offscreen so the QApplication each
    // [Application] test constructs doesn't depend on a real compositor,
    // but let an explicit override win.
    if (!qEnvironmentVariableIsSet("QT_QPA_PLATFORM")) {
        qputenv("QT_QPA_PLATFORM", "offscreen");
    }
    aide::test::installOffscreenMessageFilter();

    // No test reads or writes the user's real settings, and test processes
    // running at the same time don't share settings files.
    const aide::test::SettingsSandbox settingsSandbox;

    aide::AideSettingsProvider::provideVersionableSettings(
        std::make_shared<aide::test::MockSettings>());
    aide::AideSettingsProvider::provideUnVersionableSettings(
        std::make_shared<aide::test::MockSettings>());

    // Deliberately no QApplication here: aide::Application is itself a
    // QApplication and the [Application] tests construct one under test. A
    // process-global QApplication would collide with it, so these tests live in
    // their own executable that pre-creates nothing.
    return Catch::Session().run(argc, argv);
}
