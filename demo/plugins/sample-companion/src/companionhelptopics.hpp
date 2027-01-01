#ifndef SAMPLE_COMPANION_COMPANION_HELP_TOPICS_HPP
#define SAMPLE_COMPANION_COMPANION_HELP_TOPICS_HPP

#include <QString>

#include <aide/helptopicid.hpp>

namespace sample_companion
{
    // The Sample Companion plugin's Help Topics. Its plugin.json has no
    // helpBaseUrl, so they open on the demo's help site, at
    // <demo Help Base URL>/org.aide.demo.sample-companion/<rest>/:
    // demo/help/docs/org.aide.demo.sample-companion/.

    /// What the plugin does, the page its docsUrl names.
    [[nodiscard]] inline aide::HelpTopicId overviewHelpTopic()
    {
        return aide::HelpTopicId{
            QStringLiteral("org.aide.demo.sample-companion/overview")};
    }

    /// The Sample Companion settings page.
    [[nodiscard]] inline aide::HelpTopicId settingsHelpTopic()
    {
        return aide::HelpTopicId{
            QStringLiteral("org.aide.demo.sample-companion/settings")};
    }
} // namespace sample_companion

#endif // SAMPLE_COMPANION_COMPANION_HELP_TOPICS_HPP
