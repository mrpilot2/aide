#ifndef SAMPLE_SAMPLE_HELP_TOPICS_HPP
#define SAMPLE_SAMPLE_HELP_TOPICS_HPP

#include <QString>

#include <aide/helptopicid.hpp>

namespace sample
{
    // The Sample plugin's Help Topics, whose pages are at its helpBaseUrl:
    // demo/help/docs/plugins/sample/ in the demo's help site.

    /// The Sample Notes Tool Window.
    [[nodiscard]] inline aide::HelpTopicId notesHelpTopic()
    {
        return aide::HelpTopicId{QStringLiteral("org.aide.demo.sample/notes")};
    }

    /// The Sample settings page.
    [[nodiscard]] inline aide::HelpTopicId settingsHelpTopic()
    {
        return aide::HelpTopicId{
            QStringLiteral("org.aide.demo.sample/settings")};
    }
} // namespace sample

#endif // SAMPLE_SAMPLE_HELP_TOPICS_HPP
