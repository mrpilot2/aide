#ifndef AIDE_LOG_RECORD_MODEL_HPP
#define AIDE_LOG_RECORD_MODEL_HPP

#include <deque>

#include <QAbstractTableModel>

#include <aide/logger/qtlogsink.hpp>

namespace aide::gui
{
    /**
     * @brief The records the Log Tool Window shows, oldest first, bounded
     * like QtLogSink to its Capacity (the oldest are dropped first).
     *
     * Columns: time, level, logger, message. The level column is colored by
     * level, like spdlog's qt_color_sink, adapted to a light or dark palette.
     */
    class LogRecordModel : public QAbstractTableModel
    {
        Q_OBJECT
    public:
        enum Column : int
        {
            TimeColumn,
            LevelColumn,
            LoggerColumn,
            MessageColumn,
            ColumnCount
        };

        /// Data role giving a row's LogLevel as an int, in every column.
        static constexpr int LevelRole{Qt::UserRole};

        using QAbstractTableModel::QAbstractTableModel;

        void append(const LogRecord& record);

        [[nodiscard]] int rowCount(const QModelIndex& parent) const override;
        [[nodiscard]] int columnCount(const QModelIndex& parent) const override;
        [[nodiscard]] QVariant data(const QModelIndex& index,
                                    int role) const override;
        [[nodiscard]] QVariant headerData(int section,
                                          Qt::Orientation orientation,
                                          int role) const override;

        /// The translated name of @p level, as the level column shows it.
        [[nodiscard]] static QString levelName(LogLevel level);

    private:
        std::deque<LogRecord> m_records;
    };
} // namespace aide::gui

#endif // AIDE_LOG_RECORD_MODEL_HPP
