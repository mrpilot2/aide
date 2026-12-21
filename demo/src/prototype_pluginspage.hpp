#ifndef AIDE_DEMO_PROTOTYPE_PLUGINS_PAGE_HPP
#define AIDE_DEMO_PROTOTYPE_PLUGINS_PAGE_HPP

// PROTOTYPE, throw me away: three variants of the Plugins settings page for
// wayfinder ticket #300 (mrpilot2/aide). Fake plugins, in-memory state only.

#include <memory>

#include <aide/settings/settingspage.hpp>

namespace demo::prototype
{
    std::unique_ptr<aide::core::SettingsPage> makePluginsPagePrototype();
} // namespace demo::prototype

#endif
