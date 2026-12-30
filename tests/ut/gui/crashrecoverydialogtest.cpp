#include <vector>

#include <catch2/catch_test_macros.hpp>

#include <QApplication>
#include <QDateTime>
#include <QDialogButtonBox>
#include <QGroupBox>
#include <QPushButton>
#include <QRadioButton>
#include <QString>
#include <QTimer>
#include <QVersionNumber>

#include <aide/crashsuspect.hpp>
#include <aide/pluginid.hpp>

#include "crashrecoverydialog.hpp"

using aide::CrashDecision;
using aide::CrashSuspect;
using aide::PluginEntryPoint;
using aide::PluginId;
using aide::gui::CrashRecoveryDialog;

namespace
{
    CrashSuspect suspect(const QString& id, bool required = false)
    {
        return {.id         = PluginId{id},
                .name       = "Name of " + id,
                .version    = QVersionNumber{1, 2, 3},
                .entryPoint = PluginEntryPoint::Start,
                .time       = QDateTime::currentDateTimeUtc(),
                .required   = required};
    }

    QRadioButton* option(const CrashRecoveryDialog& dialog, const QString& id,
                         const char* name)
    {
        const auto* box =
            dialog.findChild<QGroupBox*>("aide_crashSuspect_" + id);
        REQUIRE(box != nullptr);
        return box->findChild<QRadioButton*>(name);
    }

    QPushButton* helpButton(const CrashRecoveryDialog& dialog)
    {
        return dialog.findChild<QDialogButtonBox*>()->button(
            QDialogButtonBox::Help);
    }
} // namespace

TEST_CASE("The crash recovery dialog disables a Crash Suspect by default",
          "[CrashRecoveryDialog]")
{
    const CrashRecoveryDialog dialog{{suspect("com.acme.a")}, {}};

    REQUIRE(
        dialog.findChild<QGroupBox*>("aide_crashSuspect_com.acme.a")->title() ==
        "Name of com.acme.a 1.2.3");
    REQUIRE(option(dialog, "com.acme.a", "aide_disable")->isChecked());
    REQUIRE(dialog.decisions() == std::vector{CrashDecision::Disable});
}

TEST_CASE("The crash recovery dialog returns the chosen decisions in order",
          "[CrashRecoveryDialog]")
{
    const CrashRecoveryDialog dialog{
        {suspect("com.acme.a"), suspect("com.acme.b"), suspect("com.acme.c")},
        {}};

    option(dialog, "com.acme.a", "aide_keep")->click();
    option(dialog, "com.acme.b", "aide_skip")->click();

    REQUIRE(dialog.decisions() == std::vector{CrashDecision::KeepEnabled,
                                              CrashDecision::SkipThisTime,
                                              CrashDecision::Disable});
}

TEST_CASE(
    "The crash recovery dialog offers only Skip and Keep for a Required "
    "Plugin",
    "[CrashRecoveryDialog]")
{
    const CrashRecoveryDialog dialog{{suspect("com.acme.r", true)}, {}};

    REQUIRE(option(dialog, "com.acme.r", "aide_disable") == nullptr);
    REQUIRE(option(dialog, "com.acme.r", "aide_skip")->isChecked());
    REQUIRE(dialog.decisions() == std::vector{CrashDecision::SkipThisTime});

    option(dialog, "com.acme.r", "aide_keep")->click();

    REQUIRE(dialog.decisions() == std::vector{CrashDecision::KeepEnabled});
}

TEST_CASE("The crash recovery dialog has Help only with a help function",
          "[CrashRecoveryDialog]")
{
    SECTION("without one")
    {
        const CrashRecoveryDialog dialog{{suspect("com.acme.a")}, {}};

        REQUIRE(helpButton(dialog) == nullptr);
    }
    SECTION("with one")
    {
        int shown{0};
        const CrashRecoveryDialog dialog{{suspect("com.acme.a")}, [&shown] {
                                             ++shown;
                                         }};

        helpButton(dialog)->click();

        REQUIRE(shown == 1);
    }
}

TEST_CASE("Closing the crash recovery dialog keeps the chosen decisions",
          "[CrashRecoveryDialog]")
{
    // Picks Keep and closes the dialog as soon as it is shown.
    QTimer::singleShot(0, [] {
        for (auto* widget : QApplication::topLevelWidgets()) {
            auto* dialog = qobject_cast<CrashRecoveryDialog*>(widget);
            if (dialog == nullptr || !dialog->isVisible()) { continue; }
            option(*dialog, "com.acme.a", "aide_keep")->click();
            dialog->reject();
        }
    });

    REQUIRE(CrashRecoveryDialog::ask({suspect("com.acme.a")}, {}, nullptr) ==
            std::vector{CrashDecision::KeepEnabled});
}
