#ifndef AIDE_TOOL_WINDOW_SESSION_HPP
#define AIDE_TOOL_WINDOW_SESSION_HPP

#include <memory>
#include <utility>

#include <aide/applicationconfig.hpp>
#include <aide/settings/settingspageregistry.hpp>

#include "actions/actionregistry.hpp"
#include "help/showhelpusecase.hpp"
#include "inmemorytoolwindowview.hpp"
#include "mocksettings.hpp"
#include "mockurllauncher.hpp"
#include "nulllogger.hpp"
#include "toolwindows/toolwindowmanager.hpp"

namespace aide::test
{
    /**
     * @brief A Tool Window Manager on an InMemoryToolWindowView, for tests of
     * the Tool Window rules that need no aide::Application.
     *
     * Two sessions after each other on the same @p settings are a restart.
     */
    struct ToolWindowSession
    {
        explicit ToolWindowSession(
            std::shared_ptr<MockSettings> storedSettings =
                std::make_shared<MockSettings>(),
            const ApplicationConfig& config = ApplicationConfig{})
            : settings{std::move(storedSettings)}
            , help{config, std::make_shared<MockUrlLauncher>(), logger, pages}
        {
            help.setHelpSitesChangedHandler([this] { manager.refreshHelp(); });
        }

        std::shared_ptr<MockSettings> settings;
        std::shared_ptr<NullLogger> logger{std::make_shared<NullLogger>()};
        std::shared_ptr<ActionRegistry> registry{
            std::make_shared<ActionRegistry>(*settings, logger)};
        core::SettingsPageRegistry pages;
        core::ShowHelpUseCase help;
        InMemoryToolWindowView view;
        core::ToolWindowManager manager{registry, logger, &view, *settings,
                                        help};
    };
} // namespace aide::test

#endif // AIDE_TOOL_WINDOW_SESSION_HPP
