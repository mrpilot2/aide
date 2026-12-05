#include "aide/builtintoolwindows.hpp"

#include <utility>

#include <QString>

#include "aide/logger/log_helper_macros.hpp"

using aide::BuiltInToolWindowOptions;
using aide::HelpTopicId;
using aide::HierarchicalId;
using aide::ToolWindowAnchor;
using aide::ToolWindowDescriptor;
using aide::ToolWindowSplit;

namespace
{
    struct Place
    {
        ToolWindowAnchor anchor;
        ToolWindowSplit split;
    };
} // namespace

class BuiltInToolWindowOptions::Impl
{
public:
    std::optional<Place> place;
    std::optional<bool> initiallyVisible;
    std::optional<int> initialSize;
    std::optional<QKeySequence> defaultShortcut;
};

BuiltInToolWindowOptions::BuiltInToolWindowOptions()
    : m_impl{std::make_unique<Impl>()}
{}

BuiltInToolWindowOptions::~BuiltInToolWindowOptions() = default;

BuiltInToolWindowOptions::BuiltInToolWindowOptions(
    const BuiltInToolWindowOptions& other)
    : m_impl{std::make_unique<Impl>(*other.m_impl)}
{}

BuiltInToolWindowOptions& BuiltInToolWindowOptions::operator=(
    const BuiltInToolWindowOptions& other)
{
    if (this != &other) { m_impl = std::make_unique<Impl>(*other.m_impl); }
    return *this;
}

// Like ToolWindowDescriptor: moved-from options may only be destroyed or
// assigned to.
BuiltInToolWindowOptions::BuiltInToolWindowOptions(
    BuiltInToolWindowOptions&& other) noexcept = default;

BuiltInToolWindowOptions& BuiltInToolWindowOptions::operator=(
    BuiltInToolWindowOptions&& other) noexcept = default;

BuiltInToolWindowOptions& BuiltInToolWindowOptions::setDefaultPlace(
    ToolWindowAnchor anchor, ToolWindowSplit split)
{
    m_impl->place = Place{.anchor = anchor, .split = split};
    return *this;
}

BuiltInToolWindowOptions& BuiltInToolWindowOptions::setInitiallyVisible(
    bool visible)
{
    m_impl->initiallyVisible = visible;
    return *this;
}

BuiltInToolWindowOptions& BuiltInToolWindowOptions::setInitialSize(int size)
{
    m_impl->initialSize = size;
    return *this;
}

BuiltInToolWindowOptions& BuiltInToolWindowOptions::setDefaultShortcut(
    const QKeySequence& shortcut)
{
    m_impl->defaultShortcut = shortcut;
    return *this;
}

ToolWindowDescriptor BuiltInToolWindowOptions::applyTo(
    ToolWindowDescriptor descriptor) const
{
    if (m_impl->place.has_value()) {
        descriptor.setDefaultPlace(m_impl->place->anchor, m_impl->place->split);
    }
    if (m_impl->initiallyVisible.has_value()) {
        descriptor.setInitiallyVisible(*m_impl->initiallyVisible);
    }
    if (m_impl->initialSize.has_value()) {
        descriptor.setInitialSize(*m_impl->initialSize);
    }
    if (m_impl->defaultShortcut.has_value()) {
        descriptor.setDefaultShortcut(*m_impl->defaultShortcut);
    }
    return descriptor;
}

const HierarchicalId& aide::notificationsToolWindowId()
{
    try {
        static const HierarchicalId id{"Notifications"};
        return id;
    }
    catch (...) {
        AIDE_LOG_CRITICAL("Could not create the Notifications Tool Window ID")
        std::terminate();
    }
}

const HelpTopicId& aide::notificationsToolWindowHelpTopic()
{
    static const HelpTopicId topic{QStringLiteral("notifications-tool-window")};
    return topic;
}

const HierarchicalId& aide::logToolWindowId()
{
    try {
        static const HierarchicalId id{"Log"};
        return id;
    }
    catch (...) {
        AIDE_LOG_CRITICAL("Could not create the Log Tool Window ID")
        std::terminate();
    }
}

const HelpTopicId& aide::logToolWindowHelpTopic()
{
    static const HelpTopicId topic{QStringLiteral("log-tool-window")};
    return topic;
}
