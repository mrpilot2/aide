#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "mainwindow/applicationclose.hpp"
#include "mainwindow/closecheckregistry.hpp"
#include "mockapplicationcloseview.hpp"
#include "mocksettings.hpp"
#include "recordinglogger.hpp"

using aide::CloseCheck;
using aide::CloseCheckAnswer;
using aide::CloseCheckHandle;
using aide::core::ApplicationClose;
using aide::core::CloseCheckRegistry;
using aide::test::MockApplicationCloseView;
using aide::test::MockSettings;
using aide::test::RecordingLogger;

namespace
{
    // An application whose user confirms the exit when asked.
    struct ClosingApplication
    {
        ClosingApplication() { view->userShallClickExit(); }

        // A Close Check that notes its name in calls.
        CloseCheck check(std::string name,
                         CloseCheckAnswer answer = CloseCheckAnswer::GoOn)
        {
            return [this, name = std::move(name), answer] {
                calls.push_back(name);
                return answer;
            };
        }

        std::vector<std::string> calls;
        std::shared_ptr<RecordingLogger> logger{
            std::make_shared<RecordingLogger>()};
        std::shared_ptr<MockApplicationCloseView> view{
            std::make_shared<MockApplicationCloseView>()};
        MockSettings settings;
        CloseCheckRegistry registry{logger};
        ApplicationClose appClose{view, settings, registry};
    };
} // namespace

TEST_CASE_METHOD(ClosingApplication,
                 "Close Checks run in registration order before the exit "
                 "confirmation",
                 "[CloseCheck]")
{
    bool askedBeforeChecks{false};
    registry.registerCloseCheck(check("first"));
    registry.registerCloseCheck([this, &askedBeforeChecks] {
        askedBeforeChecks = view->wasUserAsked();
        calls.emplace_back("second");
        return CloseCheckAnswer::GoOn;
    });

    REQUIRE(appClose.isCloseAllowed());
    REQUIRE(calls == std::vector<std::string>{"first", "second"});
    REQUIRE_FALSE(askedBeforeChecks);
    REQUIRE(view->wasUserAsked());
}

TEST_CASE_METHOD(ClosingApplication,
                 "The first Close Check that answers stay open ends the "
                 "attempt to close",
                 "[CloseCheck]")
{
    registry.registerCloseCheck(check("first"));
    registry.registerCloseCheck(check("second", CloseCheckAnswer::StayOpen));
    registry.registerCloseCheck(check("third"));

    REQUIRE_FALSE(appClose.isCloseAllowed());
    REQUIRE(calls == std::vector<std::string>{"first", "second"});
    REQUIRE_FALSE(view->wasUserAsked());
}

TEST_CASE_METHOD(ClosingApplication,
                 "A Close Check that throws is logged and counts as go on",
                 "[CloseCheck]")
{
    registry.registerCloseCheck(
        []() -> CloseCheckAnswer { throw std::runtime_error("disk is gone"); });
    registry.registerCloseCheck(check("next"));

    REQUIRE(appClose.isCloseAllowed());
    REQUIRE(logger->hasErrorMentioning("disk is gone"));
    REQUIRE(calls == std::vector<std::string>{"next"});
    REQUIRE(view->wasUserAsked());
}

TEST_CASE_METHOD(ClosingApplication,
                 "A Close Check that throws something other than an exception "
                 "is logged and counts as go on",
                 "[CloseCheck]")
{
    registry.registerCloseCheck([]() -> CloseCheckAnswer {
        throw 1; // NOLINT(hicpp-exception-baseclass)
    });
    registry.registerCloseCheck(check("next"));

    REQUIRE(appClose.isCloseAllowed());
    REQUIRE(logger->hasErrorMentioning("unknown exception"));
    REQUIRE(calls == std::vector<std::string>{"next"});
    REQUIRE(view->wasUserAsked());
}

TEST_CASE_METHOD(ClosingApplication, "An unregistered Close Check doesn't run",
                 "[CloseCheck]")
{
    const auto handle =
        registry.registerCloseCheck(check("gone", CloseCheckAnswer::StayOpen));
    registry.registerCloseCheck(check("kept"));

    REQUIRE(registry.unregisterCloseCheck(handle));
    REQUIRE(appClose.isCloseAllowed());
    REQUIRE(calls == std::vector<std::string>{"kept"});

    SECTION("and can't be unregistered twice")
    {
        REQUIRE_FALSE(registry.unregisterCloseCheck(handle));
        REQUIRE(logger->hasWarning());
    }
}

TEST_CASE_METHOD(ClosingApplication, "An empty Close Check is refused",
                 "[CloseCheck]")
{
    REQUIRE(registry.registerCloseCheck({}) == CloseCheckHandle{});
    REQUIRE(logger->hasWarning());
    REQUIRE(appClose.isCloseAllowed());
}

TEST_CASE_METHOD(ClosingApplication,
                 "A Close Check may unregister Close Checks while it runs",
                 "[CloseCheck]")
{
    CloseCheckHandle self;
    CloseCheckHandle later;
    self = registry.registerCloseCheck([this, &self, &later] {
        registry.unregisterCloseCheck(self);
        registry.unregisterCloseCheck(later);
        calls.emplace_back("first");
        return CloseCheckAnswer::GoOn;
    });
    later =
        registry.registerCloseCheck(check("later", CloseCheckAnswer::StayOpen));

    REQUIRE(appClose.isCloseAllowed());
    REQUIRE(calls == std::vector<std::string>{"first"});
}

TEST_CASE_METHOD(ClosingApplication,
                 "A Close Check keeps its own state between attempts to close",
                 "[CloseCheck]")
{
    // Stays open the first time only.
    registry.registerCloseCheck([asked = false]() mutable {
        return std::exchange(asked, true) ? CloseCheckAnswer::GoOn
                                          : CloseCheckAnswer::StayOpen;
    });

    REQUIRE_FALSE(appClose.isCloseAllowed());
    REQUIRE(appClose.isCloseAllowed());
}
