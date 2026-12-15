#include "logrecordmodel.hpp"

#include <chrono>

#include <QColor>
#include <QDateTime>
#include <QGuiApplication>
#include <QPalette>

using aide::LogLevel;
using aide::LogRecord;
using aide::gui::LogRecordModel;

namespace
{
    // Below this QColor lightness (0-255), the view's background counts as
    // dark - the threshold Banner and NotificationBalloon use as well.
    constexpr int DARK_THEME_LIGHTNESS_THRESHOLD{128};

    bool hasDarkBackground()
    {
        return QGuiApplication::palette().color(QPalette::Base).lightness() <
               DARK_THEME_LIGHTNESS_THRESHOLD;
    }

    // The level colors of spdlog's qt_color_sink: bright ones on a dark
    // background, their dark variants on a light one.
    QVariant levelForeground(LogLevel level)
    {
        const bool dark = hasDarkBackground();
        switch (level) {
        case LogLevel::Trace:
            return QColor(dark ? Qt::gray : Qt::darkGray);
        case LogLevel::Debug:
            return QColor(dark ? Qt::cyan : Qt::darkCyan);
        case LogLevel::Info:
            return QColor(dark ? Qt::green : Qt::darkGreen);
        case LogLevel::Warn:
            return QColor(dark ? Qt::yellow : Qt::darkYellow);
        case LogLevel::Error:
            return QColor(Qt::red);
        case LogLevel::Critical:
            return QColor(Qt::white);
        case LogLevel::Off:
            break;
        }
        return {};
    }

    QVariant levelBackground(LogLevel level)
    {
        if (level == LogLevel::Critical) { return QColor(Qt::red); }
        return {};
    }
} // namespace

void LogRecordModel::append(const LogRecord& record)
{
    if (m_records.size() == QtLogSink::Capacity) {
        beginRemoveRows({}, 0, 0);
        m_records.pop_front();
        endRemoveRows();
    }
    const auto row = static_cast<int>(m_records.size());
    beginInsertRows({}, row, row);
    m_records.push_back(record);
    endInsertRows();
}

int LogRecordModel::rowCount(const QModelIndex& parent) const
{
    return parent.isValid() ? 0 : static_cast<int>(m_records.size());
}

int LogRecordModel::columnCount(const QModelIndex& parent) const
{
    return parent.isValid() ? 0 : ColumnCount;
}

QVariant LogRecordModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || index.row() >= rowCount({})) { return {}; }
    const auto& record = m_records.at(static_cast<std::size_t>(index.row()));

    if (role == LevelRole) { return static_cast<int>(record.level); }
    if (index.column() == LevelColumn) {
        if (role == Qt::ForegroundRole) {
            return levelForeground(record.level);
        }
        if (role == Qt::BackgroundRole) {
            return levelBackground(record.level);
        }
    }
    if (role != Qt::DisplayRole) { return {}; }

    switch (index.column()) {
    case TimeColumn:
        return QDateTime::fromMSecsSinceEpoch(
                   std::chrono::duration_cast<std::chrono::milliseconds>(
                       record.timestamp.time_since_epoch())
                       .count())
            .toString(QStringLiteral("HH:mm:ss.zzz"));
    case LevelColumn:
        return levelName(record.level);
    case LoggerColumn:
        return record.loggerName;
    case MessageColumn:
        return record.message;
    default:
        return {};
    }
}

QVariant LogRecordModel::headerData(int section, Qt::Orientation orientation,
                                    int role) const
{
    if (orientation != Qt::Horizontal || role != Qt::DisplayRole) { return {}; }
    switch (section) {
    case TimeColumn:
        return tr("Time");
    case LevelColumn:
        return tr("Level");
    case LoggerColumn:
        return tr("Logger");
    case MessageColumn:
        return tr("Message");
    default:
        return {};
    }
}

QString LogRecordModel::levelName(LogLevel level)
{
    switch (level) {
    case LogLevel::Trace:
        return tr("Trace");
    case LogLevel::Debug:
        return tr("Debug");
    case LogLevel::Info:
        return tr("Info");
    case LogLevel::Warn:
        return tr("Warning");
    case LogLevel::Error:
        return tr("Error");
    case LogLevel::Critical:
        return tr("Critical");
    case LogLevel::Off:
        break;
    }
    return {};
}
