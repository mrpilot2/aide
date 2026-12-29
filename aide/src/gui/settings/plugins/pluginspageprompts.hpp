#ifndef AIDE_PLUGINS_PAGE_PROMPTS_HPP
#define AIDE_PLUGINS_PAGE_PROMPTS_HPP

#include <QString>

namespace aide::gui
{
    // The questions and messages of the Plugins settings page, which tests
    // answer instead of the user.
    class PluginsPagePrompts
    {
    public:
        PluginsPagePrompts()          = default;
        virtual ~PluginsPagePrompts() = default;

        PluginsPagePrompts(const PluginsPagePrompts&)            = delete;
        PluginsPagePrompts& operator=(const PluginsPagePrompts&) = delete;
        PluginsPagePrompts(PluginsPagePrompts&&)                 = delete;
        PluginsPagePrompts& operator=(PluginsPagePrompts&&)      = delete;

        // Whether the user goes on with what @p text describes.
        [[nodiscard]] virtual bool confirm(const QString& text) = 0;

        virtual void inform(const QString& text) = 0;

        virtual void warn(const QString& text) = 0;
    };
} // namespace aide::gui

#endif // AIDE_PLUGINS_PAGE_PROMPTS_HPP
