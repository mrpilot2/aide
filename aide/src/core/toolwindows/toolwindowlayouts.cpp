#include "toolwindowlayouts.hpp"

#include <algorithm>
#include <utility>

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QJsonValue>

using aide::core::ToolWindowArrangement;
using aide::core::ToolWindowLayouts;

namespace
{
    constexpr auto VERSION_KEY{"version"};
    constexpr auto LAYOUTS_KEY{"layouts"};
    constexpr auto NAME_KEY{"name"};
    constexpr auto ARRANGEMENT_KEY{"arrangement"};
    constexpr auto APPLIED_KEY{"applied"};
    constexpr auto APPLIED_DEFAULT{"default"};
    constexpr auto APPLIED_LAYOUT_KEY{"layout"};
} // namespace

QStringList ToolWindowLayouts::names() const
{
    QStringList names;
    for (const auto& layout : m_layouts) {
        names << layout.name;
    }
    return names;
}

const ToolWindowArrangement* ToolWindowLayouts::find(const QString& name) const
{
    const auto it = layout(name);
    return it == m_layouts.end() ? nullptr : &it->arrangement;
}

bool ToolWindowLayouts::isAvailable(const QString& name) const
{
    const auto trimmed = name.trimmed();
    return !trimmed.isEmpty() && layout(trimmed) == m_layouts.end();
}

bool ToolWindowLayouts::add(const QString& name,
                            ToolWindowArrangement arrangement)
{
    if (!isAvailable(name)) { return false; }
    m_layouts.push_back(
        Layout{.name = name.trimmed(), .arrangement = std::move(arrangement)});
    return true;
}

bool ToolWindowLayouts::rename(const QString& name, const QString& newName)
{
    const auto it = layout(name);
    if (it == m_layouts.end()) { return false; }
    if (newName.trimmed() == name) { return true; }
    if (!isAvailable(newName)) { return false; }

    it->name = newName.trimmed();
    if (m_applied == name) { m_applied = it->name; }
    return true;
}

bool ToolWindowLayouts::remove(const QString& name)
{
    const auto it = layout(name);
    if (it == m_layouts.end()) { return false; }
    m_layouts.erase(it);
    if (m_applied == name) { m_applied.reset(); }
    return true;
}

void ToolWindowLayouts::setDefaultApplied()
{
    m_defaultApplied = true;
    m_applied.reset();
}

void ToolWindowLayouts::setApplied(const QString& name)
{
    if (layout(name) == m_layouts.end()) { return; }
    m_defaultApplied = false;
    m_applied        = name;
}

bool ToolWindowLayouts::isDefaultApplied() const
{
    return m_defaultApplied;
}

std::optional<QString> ToolWindowLayouts::applied() const
{
    return m_applied;
}

QByteArray ToolWindowLayouts::toJson() const
{
    QJsonArray layouts;
    for (const auto& layout : m_layouts) {
        layouts.append(
            QJsonObject{{NAME_KEY, layout.name},
                        {ARRANGEMENT_KEY, layout.arrangement.toJsonObject()}});
    }
    QJsonObject root{{VERSION_KEY, VERSION}, {LAYOUTS_KEY, layouts}};
    if (m_defaultApplied) {
        root.insert(APPLIED_KEY, APPLIED_DEFAULT);
    } else if (m_applied.has_value()) {
        root.insert(APPLIED_KEY, QJsonObject{{APPLIED_LAYOUT_KEY, *m_applied}});
    }
    return QJsonDocument{root}.toJson(QJsonDocument::Compact);
}

std::optional<ToolWindowLayouts> ToolWindowLayouts::fromJson(
    const QByteArray& json, std::string& error)
{
    QJsonParseError parseError{};
    const auto document = QJsonDocument::fromJson(json, &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        error = "they are not readable";
        return {};
    }
    const auto root = document.object();
    if (root.value(VERSION_KEY).toInt(-1) != VERSION) {
        error = "their version is not " + std::to_string(VERSION);
        return {};
    }
    if (!root.value(LAYOUTS_KEY).isArray()) {
        error = "they have no layouts";
        return {};
    }

    ToolWindowLayouts layouts;
    const auto layoutValues = root.value(LAYOUTS_KEY).toArray();
    for (const auto value : layoutValues) {
        const auto object = value.toObject();
        const auto name   = object.value(NAME_KEY).toString();
        std::string arrangementError;
        auto arrangement = ToolWindowArrangement::fromJsonObject(
            object.value(ARRANGEMENT_KEY).toObject(), arrangementError);
        if (!arrangement) {
            error = R"(the layout ")" + name.toStdString() + R"(" is not )" +
                    "readable: " + arrangementError;
            return {};
        }
        if (!layouts.add(name, std::move(*arrangement))) {
            error = R"(the layout name ")" + name.toStdString() +
                    R"(" is empty or not unique)";
            return {};
        }
    }

    if (const auto applied = root.value(APPLIED_KEY);
        applied.toString() == QLatin1String(APPLIED_DEFAULT)) {
        layouts.setDefaultApplied();
    } else if (applied.isObject()) {
        layouts.setApplied(
            applied.toObject().value(APPLIED_LAYOUT_KEY).toString());
    }
    return layouts;
}

std::vector<ToolWindowLayouts::Layout>::iterator ToolWindowLayouts::layout(
    const QString& name)
{
    return std::ranges::find(m_layouts, name, &Layout::name);
}

std::vector<ToolWindowLayouts::Layout>::const_iterator
ToolWindowLayouts::layout(const QString& name) const
{
    return std::ranges::find(m_layouts, name, &Layout::name);
}
