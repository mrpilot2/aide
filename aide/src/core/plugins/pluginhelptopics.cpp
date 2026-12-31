#include "pluginhelptopics.hpp"

#include <format>

#include "contributiongate.hpp"
#include "help/showhelpusecase.hpp"

using aide::core::PluginHelpTopics;

PluginHelpTopics::PluginHelpTopics(const ContributionGate& gate,
                                   ShowHelpUseCase& help,
                                   const PluginDescriptor& descriptor)
    : m_gate{gate}
    , m_help{help}
    , m_pluginId{descriptor.id()}
{
    m_help.addPlugin(m_pluginId, descriptor.helpBaseUrl());
}

void PluginHelpTopics::removeAll()
{
    m_help.removePlugin(m_pluginId);
}

bool PluginHelpTopics::declareHelpTopic(const HelpTopicId& id)
{
    if (!m_gate.canContribute()) { return false; }

    const auto prefix = m_pluginId.value() + '/';
    if (!id.value().startsWith(prefix) || id.value().size() == prefix.size()) {
        m_gate.refuse(std::format(R"(the Help Topic "{}" isn't "{}<rest>")",
                                  id.value().toStdString(),
                                  prefix.toStdString()));
        return false;
    }

    m_help.declarePluginHelpTopic(m_pluginId, id);
    return true;
}
