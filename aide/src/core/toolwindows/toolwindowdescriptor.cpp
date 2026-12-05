#include "aide/toolwindowdescriptor.hpp"

#include <utility>

using aide::HelpTopicId;
using aide::HierarchicalId;
using aide::ToolWindowAnchor;
using aide::ToolWindowDescriptor;
using aide::ToolWindowSplit;

class ToolWindowDescriptor::Impl
{
public:
    Impl(HierarchicalId toolWindowId, QString toolWindowTitle)
        : id{std::move(toolWindowId)}
        , title{std::move(toolWindowTitle)}
    {}

    HierarchicalId id;
    QString title;
    QIcon icon;
    ToolWindowAnchor anchor{ToolWindowAnchor::Left};
    ToolWindowSplit split{ToolWindowSplit::Primary};
    bool initiallyVisible{false};
    std::optional<int> initialSize;
    QKeySequence defaultShortcut;
    HelpTopicId helpTopic;
};

ToolWindowDescriptor::ToolWindowDescriptor(HierarchicalId id, QString title)
    : m_impl{std::make_unique<Impl>(std::move(id), std::move(title))}
{}

ToolWindowDescriptor::~ToolWindowDescriptor() = default;

ToolWindowDescriptor::ToolWindowDescriptor(const ToolWindowDescriptor& other)
    : m_impl{std::make_unique<Impl>(*other.m_impl)}
{}

ToolWindowDescriptor& ToolWindowDescriptor::operator=(
    const ToolWindowDescriptor& other)
{
    if (this != &other) { m_impl = std::make_unique<Impl>(*other.m_impl); }
    return *this;
}

// Like ApplicationConfig: a moved-from descriptor may only be destroyed or
// assigned to.
ToolWindowDescriptor::ToolWindowDescriptor(
    ToolWindowDescriptor&& other) noexcept = default;

ToolWindowDescriptor& ToolWindowDescriptor::operator=(
    ToolWindowDescriptor&& other) noexcept = default;

const HierarchicalId& ToolWindowDescriptor::id() const
{
    return m_impl->id;
}

const QString& ToolWindowDescriptor::title() const
{
    return m_impl->title;
}

ToolWindowDescriptor& ToolWindowDescriptor::setIcon(const QIcon& icon)
{
    m_impl->icon = icon;
    return *this;
}

const QIcon& ToolWindowDescriptor::icon() const
{
    return m_impl->icon;
}

ToolWindowDescriptor& ToolWindowDescriptor::setDefaultPlace(
    ToolWindowAnchor anchor, ToolWindowSplit split)
{
    m_impl->anchor = anchor;
    m_impl->split  = split;
    return *this;
}

ToolWindowAnchor ToolWindowDescriptor::defaultAnchor() const
{
    return m_impl->anchor;
}

ToolWindowSplit ToolWindowDescriptor::defaultSplit() const
{
    return m_impl->split;
}

ToolWindowDescriptor& ToolWindowDescriptor::setInitiallyVisible(bool visible)
{
    m_impl->initiallyVisible = visible;
    return *this;
}

bool ToolWindowDescriptor::isInitiallyVisible() const
{
    return m_impl->initiallyVisible;
}

ToolWindowDescriptor& ToolWindowDescriptor::setInitialSize(int size)
{
    m_impl->initialSize = size;
    return *this;
}

std::optional<int> ToolWindowDescriptor::initialSize() const
{
    return m_impl->initialSize;
}

ToolWindowDescriptor& ToolWindowDescriptor::setDefaultShortcut(
    const QKeySequence& shortcut)
{
    m_impl->defaultShortcut = shortcut;
    return *this;
}

const QKeySequence& ToolWindowDescriptor::defaultShortcut() const
{
    return m_impl->defaultShortcut;
}

ToolWindowDescriptor& ToolWindowDescriptor::setHelpTopic(
    const HelpTopicId& topic)
{
    m_impl->helpTopic = topic;
    return *this;
}

const HelpTopicId& ToolWindowDescriptor::helpTopic() const
{
    return m_impl->helpTopic;
}
