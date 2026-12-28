#include "notificationlogmodel.hpp"

#include <algorithm>
#include <ranges>
#include <utility>

#include <aide/notificationmanager.hpp>

using aide::NotificationId;
using aide::NotificationManager;
using aide::core::NotificationLogModel;

NotificationLogModel::NotificationLogModel(
    aide::NotificationManagerInterface& manager, QObject* parent)
    : QAbstractListModel(parent)
    , m_manager(manager)
    , m_entries(manager.notifications())
{
    // notifications() is chronological ascending (monotonic id order);
    // reverse once here so the model itself is newest-first throughout.
    std::ranges::reverse(m_entries);

    if (const auto* source = dynamic_cast<NotificationManager*>(&m_manager)) {
        connect(source, &NotificationManager::notificationPosted, this,
                &NotificationLogModel::onNotificationPosted);
        connect(source, &NotificationManager::notificationRemoved, this,
                &NotificationLogModel::onNotificationRemoved);
        connect(source, &NotificationManager::notificationUpdated, this,
                &NotificationLogModel::onNotificationUpdated);
        connect(source, &NotificationManager::notificationsCleared, this,
                &NotificationLogModel::onNotificationsCleared);
    }
}

// NOLINTNEXTLINE
int NotificationLogModel::rowCount(const QModelIndex& parent) const
{
    if (parent.isValid()) { return 0; }
    return static_cast<int>(m_entries.size());
}

QVariant NotificationLogModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid()) { return {}; }
    const auto row = static_cast<std::size_t>(index.row());
    if (row >= m_entries.size()) { return {}; }

    if (role == NotificationRole) {
        return QVariant::fromValue(m_entries[row]);
    }

    return {};
}

const aide::Notification& NotificationLogModel::notificationAt(int row) const
{
    return m_entries.at(static_cast<std::size_t>(row));
}

int NotificationLogModel::rowOf(NotificationId id) const
{
    const auto found = std::ranges::find_if(
        m_entries, [id](const auto& entry) { return entry.id == id; });
    return found == m_entries.end()
               ? -1
               : static_cast<int>(std::distance(m_entries.begin(), found));
}

void NotificationLogModel::onNotificationPosted(NotificationId id)
{
    const auto notification = m_manager.notification(id);
    if (!notification.has_value()) { return; }

    beginInsertRows(QModelIndex(), 0, 0);
    m_entries.insert(m_entries.begin(), *notification);
    endInsertRows();
}

void NotificationLogModel::onNotificationRemoved(NotificationId id)
{
    const int row = rowOf(id);
    if (row < 0) { return; }

    beginRemoveRows(QModelIndex(), row, row);
    m_entries.erase(m_entries.begin() + row);
    endRemoveRows();
}

void NotificationLogModel::onNotificationUpdated(NotificationId id)
{
    const int row = rowOf(id);
    if (row < 0) { return; }

    if (auto notification = m_manager.notification(id)) {
        m_entries.at(static_cast<std::size_t>(row)) = std::move(*notification);
    }
    const QModelIndex changed = index(row);
    emit dataChanged(changed, changed);
}

void NotificationLogModel::onNotificationsCleared()
{
    beginResetModel();
    m_entries.clear();
    endResetModel();
}
