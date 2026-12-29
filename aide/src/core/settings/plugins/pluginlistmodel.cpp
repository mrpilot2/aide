#include "pluginlistmodel.hpp"

#include <algorithm>
#include <iterator>
#include <map>
#include <utility>

#include <QFileInfo>

#include "settings/plugins/pluginstatus.hpp"
#include "settings/searchpattern.hpp"
#include "settings/textmatcher.hpp"

using aide::PluginId;
using aide::PluginRecord;
using aide::core::PluginListModel;

namespace
{
    // The internal ID of a section's index; a Plugin's is its section's row
    // plus one.
    constexpr quintptr sectionId{0};

    bool lessByName(const PluginRecord& lhs, const PluginRecord& rhs)
    {
        return lhs.displayName().localeAwareCompare(rhs.displayName()) < 0;
    }
} // namespace

PluginListModel::PluginListModel(GroupDisplayName groupDisplayName,
                                 QObject* parent)
    : QAbstractItemModel(parent)
    , m_groupDisplayName(std::move(groupDisplayName))
{}

void PluginListModel::setPlugins(std::vector<PluginRecord> plugins)
{
    beginResetModel();
    m_plugins = std::move(plugins);
    rebuildSections();
    endResetModel();
}

const std::vector<PluginRecord>& PluginListModel::plugins() const
{
    return m_plugins;
}

void PluginListModel::setFilter(const QString& pattern)
{
    beginResetModel();
    m_filterWords = tokenizeSearchPattern(pattern);
    rebuildSections();
    endResetModel();
}

QModelIndex PluginListModel::indexOf(const PluginId& id) const
{
    for (std::size_t section = 0; section < m_sections.size(); ++section) {
        const auto& members = m_sections[section].plugins;
        const auto it =
            std::ranges::find_if(members, [this, &id](std::size_t plugin) {
                return m_plugins[plugin].descriptor.id() == id;
            });
        if (it != members.end()) {
            return createIndex(static_cast<int>(it - members.begin()), 0,
                               static_cast<quintptr>(section) + 1);
        }
    }
    return {};
}

std::optional<PluginRecord> PluginListModel::recordAt(
    const QModelIndex& index) const
{
    if (const auto* record = pluginAt(index)) { return *record; }
    return std::nullopt;
}

QString PluginListModel::groupTitle(const PluginRecord& record) const
{
    const auto& group = record.descriptor.group();
    if (group.isEmpty()) { return tr("Other"); }
    return m_groupDisplayName ? m_groupDisplayName(group) : group;
}

bool PluginListModel::matchesAnyName(const QStringList& words) const
{
    return std::ranges::any_of(names(), [&words](const QString& name) {
        return matchesAnyWord(name, words);
    });
}

double PluginListModel::namesScore(const QStringList& words) const
{
    return TextMatcher::score(names(), words);
}

QModelIndex PluginListModel::index(int row, int column,
                                   const QModelIndex& parent) const
{
    if (!hasIndex(row, column, parent)) { return {}; }
    if (!parent.isValid()) { return createIndex(row, column, sectionId); }
    return createIndex(row, column, static_cast<quintptr>(parent.row()) + 1);
}

QModelIndex PluginListModel::parent(const QModelIndex& child) const
{
    if (!child.isValid() || child.internalId() == sectionId) { return {}; }
    return createIndex(static_cast<int>(child.internalId() - 1), 0, sectionId);
}

int PluginListModel::rowCount(const QModelIndex& parent) const
{
    if (!parent.isValid()) { return static_cast<int>(m_sections.size()); }
    if (parent.internalId() != sectionId || parent.column() != 0) { return 0; }
    return static_cast<int>(
        m_sections[static_cast<std::size_t>(parent.row())].plugins.size());
}

int PluginListModel::columnCount(const QModelIndex& /*parent*/) const
{
    return 1;
}

QVariant PluginListModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid()) { return {}; }
    if (index.internalId() == sectionId) {
        if (role != Qt::DisplayRole) { return {}; }
        return m_sections[static_cast<std::size_t>(index.row())].title;
    }
    const auto* record = pluginAt(index);
    if (record == nullptr) { return {}; }
    switch (role) {
    case Qt::DisplayRole:
        return record->displayName();
    case VersionRole:
        return record->descriptor.version().toString();
    case VendorRole:
        return record->descriptor.vendor();
    case StatusRole:
        return pluginStatusText(*record);
    case ToneRole:
        return QVariant::fromValue(pluginStatusTone(*record));
    case TagsRole:
        return pluginTags(*record, m_plugins);
    default:
        return {};
    }
}

Qt::ItemFlags PluginListModel::flags(const QModelIndex& index) const
{
    if (!index.isValid()) { return Qt::NoItemFlags; }
    if (index.internalId() == sectionId) { return Qt::ItemIsEnabled; }
    return Qt::ItemIsEnabled | Qt::ItemIsSelectable;
}

void PluginListModel::rebuildSections()
{
    Section attention{.title = tr("Needs attention"), .plugins = {}};
    Section other{.title = tr("Other"), .plugins = {}};
    std::map<QString, Section> groups;

    for (std::size_t i = 0; i < m_plugins.size(); ++i) {
        const auto& record = m_plugins[i];
        if (!passesFilter(record)) { continue; }
        if (needsAttention(record)) {
            attention.plugins.push_back(i);
        } else if (record.descriptor.group().isEmpty()) {
            other.plugins.push_back(i);
        } else {
            const auto title = groupTitle(record);
            groups.try_emplace(title, Section{.title = title, .plugins = {}})
                .first->second.plugins.push_back(i);
        }
    }

    std::vector<Section> sections;
    sections.push_back(std::move(attention));
    std::vector<Section> sortedGroups;
    sortedGroups.reserve(groups.size());
    for (auto& [title, section] : groups) {
        sortedGroups.push_back(std::move(section));
    }
    std::ranges::sort(sortedGroups, [](const auto& lhs, const auto& rhs) {
        return lhs.title.localeAwareCompare(rhs.title) < 0;
    });
    std::ranges::move(sortedGroups, std::back_inserter(sections));
    sections.push_back(std::move(other));

    std::erase_if(sections,
                  [](const auto& section) { return section.plugins.empty(); });
    for (auto& section : sections) {
        std::ranges::sort(section.plugins,
                          [this](std::size_t lhs, std::size_t rhs) {
                              return lessByName(m_plugins[lhs], m_plugins[rhs]);
                          });
    }
    m_sections = std::move(sections);
}

bool PluginListModel::passesFilter(const PluginRecord& record) const
{
    const auto& descriptor = record.descriptor;
    const QStringList texts{record.displayName(),
                            descriptor.id().value(),
                            descriptor.vendor(),
                            descriptor.group(),
                            groupTitle(record),
                            descriptor.description(),
                            QFileInfo{record.libraryPath}.fileName()};
    return std::ranges::all_of(m_filterWords, [&texts](const QString& word) {
        return std::ranges::any_of(texts, [&word](const QString& text) {
            return text.contains(word, Qt::CaseInsensitive);
        });
    });
}

const PluginRecord* PluginListModel::pluginAt(const QModelIndex& index) const
{
    if (!index.isValid() || index.internalId() == sectionId) { return nullptr; }
    const auto& section =
        m_sections[static_cast<std::size_t>(index.internalId() - 1)];
    return &m_plugins[section.plugins[static_cast<std::size_t>(index.row())]];
}

QStringList PluginListModel::names() const
{
    QStringList result;
    result.reserve(static_cast<qsizetype>(m_plugins.size()));
    for (const auto& record : m_plugins) {
        result << record.displayName();
    }
    return result;
}
