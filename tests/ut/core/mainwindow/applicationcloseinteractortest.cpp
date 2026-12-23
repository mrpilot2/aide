#include <memory>

#include <catch2/catch_test_macros.hpp>

#include "mainwindow/applicationclose.hpp"
#include "mainwindow/closecheckregistry.hpp"
#include "mockapplicationcloseview.hpp"
#include "mocksettings.hpp"
#include "nulllogger.hpp"
#include "settings/commonsettingskeys.hpp"

using aide::core::ApplicationClose;
using aide::core::CloseCheckRegistry;
using aide::core::settings::KEYS;
using aide::test::MockApplicationCloseView;
using aide::test::MockSettings;
using aide::test::NullLogger;

TEST_CASE("Any application close interactor")
{
    auto appCloseView = std::make_shared<MockApplicationCloseView>();
    auto settings     = MockSettings();

    const CloseCheckRegistry closeChecks(std::make_shared<NullLogger>());

    const ApplicationClose appClose(appCloseView, settings, closeChecks);

    SECTION("asks user to confirm close if option is set")
    {
        [[maybe_unused]] auto res = appClose.isCloseAllowed();
        REQUIRE(appCloseView->wasUserAsked());
    }

    SECTION("does not ask user to confirm close if option is not set")
    {
        settings.setValue(KEYS().SYSTEM.ASK_EXIT_CONFIRMATION, false);

        auto res = appClose.isCloseAllowed();
        REQUIRE(appCloseView->wasUserAsked() == false);
        REQUIRE(res == true);
    }

    SECTION("allows to close application on user decision")
    {
        appCloseView->userShallClickExit();

        [[maybe_unused]] auto res = appClose.isCloseAllowed();
        REQUIRE(appCloseView->wasUserAsked());
        REQUIRE(res == true);
    }

    SECTION(" does not close application if user clicks Cancel")
    {
        appCloseView->userShallClickCancel();

        [[maybe_unused]] auto res = appClose.isCloseAllowed();
        REQUIRE(appCloseView->wasUserAsked());
        REQUIRE(res == false);
    }

    SECTION(" updates setting if user decides to not be asked again")
    {
        appCloseView->userShallSelectToNotBeAskedAgain();

        [[maybe_unused]] auto res = appClose.isCloseAllowed();

        REQUIRE(settings.value(KEYS().SYSTEM.ASK_EXIT_CONFIRMATION).toBool() ==
                false);
    }

    SECTION(" does not change setting if user decides to be asked again")
    {
        settings.setValue(KEYS().SYSTEM.ASK_EXIT_CONFIRMATION, true);

        appCloseView->userShallSelectToBeAskedAgain();

        [[maybe_unused]] auto res = appClose.isCloseAllowed();

        REQUIRE(settings
                    .value(KEYS().SYSTEM.ASK_EXIT_CONFIRMATION,
                           "AskExitConfirmation")
                    .toBool() == true);
    }
}
