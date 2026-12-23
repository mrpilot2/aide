#include <array>
#include <cstddef>
#include <cstdint>

#include <catch2/catch_test_macros.hpp>

#include <QColor>
#include <QGuiApplication>
#include <QList>
#include <QPalette>
#include <QString>

#include <aide/logger/qtlogsink.hpp>

#include "logrecordmodel.hpp"

using aide::LogLevel;
using aide::LogRecord;
using aide::QtLogSink;
using aide::gui::LogRecordModel;

namespace
{
    LogRecord makeRecord(std::uint64_t sequence, LogLevel level,
                         const QString& message)
    {
        LogRecord record;
        record.sequence   = sequence;
        record.level      = level;
        record.loggerName = "test";
        record.message    = message;
        return record;
    }

    QString messageAt(const LogRecordModel& model, int row)
    {
        return model.index(row, LogRecordModel::MessageColumn)
            .data()
            .toString();
    }

    // Sets the application palette's Base color, restoring the original
    // palette when it goes out of scope.
    class BasePalette
    {
    public:
        explicit BasePalette(const QColor& base)
            : m_original{QGuiApplication::palette()}
        {
            auto palette = m_original;
            palette.setColor(QPalette::Base, base);
            QGuiApplication::setPalette(palette);
        }

        ~BasePalette() { QGuiApplication::setPalette(m_original); }

        BasePalette(const BasePalette&)            = delete;
        BasePalette& operator=(const BasePalette&) = delete;
        BasePalette(BasePalette&&)                 = delete;
        BasePalette& operator=(BasePalette&&)      = delete;

    private:
        QPalette m_original;
    };

    constexpr std::array RECORD_LEVELS{LogLevel::Trace, LogLevel::Debug,
                                       LogLevel::Info,  LogLevel::Warn,
                                       LogLevel::Error, LogLevel::Critical};

    // The level column's foreground of one record per level, Trace first.
    QList<QColor> levelColors()
    {
        LogRecordModel model;
        std::uint64_t sequence{0};
        for (const auto level : RECORD_LEVELS) {
            model.append(makeRecord(sequence++, level, "a record"));
        }
        QList<QColor> colors;
        for (int row = 0; row < model.rowCount({}); ++row) {
            colors << model.index(row, LogRecordModel::LevelColumn)
                          .data(Qt::ForegroundRole)
                          .value<QColor>();
        }
        return colors;
    }

    void requireValidAndDistinct(const QList<QColor>& colors)
    {
        REQUIRE(colors.size() == static_cast<int>(RECORD_LEVELS.size()));
        for (const auto& color : colors) {
            REQUIRE(color.isValid());
            REQUIRE(colors.count(color) == 1);
        }
    }
} // namespace

TEST_CASE("LogRecordModel keeps only the newest Capacity records",
          "[LogRecordModel]")
{
    constexpr auto capacity{QtLogSink::Capacity};
    LogRecordModel model;

    for (std::size_t i = 0; i <= capacity; ++i) {
        model.append(makeRecord(i, LogLevel::Info, QString::number(i)));
    }

    REQUIRE(model.rowCount({}) == static_cast<int>(capacity));
    REQUIRE(messageAt(model, 0) == "1");
    REQUIRE(messageAt(model, model.rowCount({}) - 1) ==
            QString::number(capacity));
}

TEST_CASE("LogRecordModel colors every level differently on a light palette",
          "[LogRecordModel]")
{
    const BasePalette light{Qt::white};

    requireValidAndDistinct(levelColors());
}

TEST_CASE("LogRecordModel colors every level differently on a dark palette",
          "[LogRecordModel]")
{
    const BasePalette dark{Qt::black};

    requireValidAndDistinct(levelColors());
}

TEST_CASE("LogRecordModel shows no level name or color for LogLevel::Off",
          "[LogRecordModel]")
{
    LogRecordModel model;
    model.append(makeRecord(0, LogLevel::Off, "an Off record"));
    const auto level = model.index(0, LogRecordModel::LevelColumn);

    REQUIRE(LogRecordModel::levelName(LogLevel::Off).isEmpty());
    REQUIRE(level.data().toString().isEmpty());
    REQUIRE_FALSE(level.data(Qt::ForegroundRole).isValid());
    REQUIRE_FALSE(level.data(Qt::BackgroundRole).isValid());
}

TEST_CASE("LogRecordModel has horizontal headers for its columns only",
          "[LogRecordModel]")
{
    const LogRecordModel model;

    REQUIRE(model.headerData(LogRecordModel::MessageColumn, Qt::Horizontal,
                             Qt::DisplayRole) == "Message");
    REQUIRE_FALSE(model
                      .headerData(LogRecordModel::ColumnCount, Qt::Horizontal,
                                  Qt::DisplayRole)
                      .isValid());
    REQUIRE_FALSE(model.headerData(0, Qt::Vertical, Qt::DisplayRole).isValid());
}
