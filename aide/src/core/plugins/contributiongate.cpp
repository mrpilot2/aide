#include "contributiongate.hpp"

#include <format>
#include <utility>

#include <QThread>

#include <string_view>

using aide::HierarchicalId;
using aide::LoggerPtr;
using aide::core::ContributionGate;

ContributionGate::ContributionGate(const char* pluginId, LoggerPtr logger)
    : m_pluginId{pluginId}
    , m_logger{std::move(logger)}
    , m_guiThread{QThread::currentThread()}
{}

void ContributionGate::close()
{
    m_open = false;
}

bool ContributionGate::canContribute() const
{
    if (!isOnGuiThread()) { return false; }
    if (!m_open) {
        refuse(
            "it can use its Plugin Context only from start() until stop() "
            "returns");
    }
    return m_open;
}

bool ContributionGate::canContribute(const HierarchicalId& id) const
{
    return canContribute() && isOwn(id);
}

bool ContributionGate::canRemove() const
{
    return isOnGuiThread() && m_open;
}

bool ContributionGate::isOnGuiThread() const
{
    if (QThread::currentThread() == m_guiThread) { return true; }
    refuse("it can use its Plugin Context only on the GUI thread");
    return false;
}

bool ContributionGate::isOwn(const HierarchicalId& id) const
{
    if (id.begin() != id.end() && std::string_view{*id.begin()} == m_pluginId) {
        return true;
    }
    refuse(std::format(
        R"(the first level of the ID "{}" isn't its Plugin ID (see )"
        "PluginContext::makeId())",
        id.name()));
    return false;
}

void ContributionGate::refuse(const std::string& why) const
{
    m_logger->error("Refusing a call of plugin {}: {}", m_pluginId, why);
}

const char* ContributionGate::pluginId() const
{
    return m_pluginId;
}

const LoggerPtr& ContributionGate::logger() const
{
    return m_logger;
}
