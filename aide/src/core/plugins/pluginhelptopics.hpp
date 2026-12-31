#ifndef AIDE_PLUGIN_HELP_TOPICS_HPP
#define AIDE_PLUGIN_HELP_TOPICS_HPP

#include <aide/helptopicid.hpp>
#include <aide/plugindescriptor.hpp>

namespace aide::core
{
    class ContributionGate;
    class ShowHelpUseCase;

    /// Makes a Plugin's Help Topics open on its help site and declares them,
    /// and removes both again.
    class PluginHelpTopics
    {
    public:
        /// Adds the Plugin of @p descriptor to @p help, so that its topics
        /// open on its own help site from now on, if it has one.
        /// @param gate and @p help must outlive this object.
        PluginHelpTopics(const ContributionGate& gate, ShowHelpUseCase& help,
                         const PluginDescriptor& descriptor);

        /// Removes the Plugin and its topics from the help. Close the gate
        /// before.
        void removeAll();

        /// See PluginContext::declareHelpTopic().
        bool declareHelpTopic(const HelpTopicId& id);

    private:
        const ContributionGate& m_gate;
        ShowHelpUseCase& m_help;
        PluginId m_pluginId;
    };
} // namespace aide::core

#endif // AIDE_PLUGIN_HELP_TOPICS_HPP
