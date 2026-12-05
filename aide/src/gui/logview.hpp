#ifndef AIDE_LOG_VIEW_HPP
#define AIDE_LOG_VIEW_HPP

#include <cstdint>
#include <optional>

#include <QWidget>

#include <aide/logger/qtlogsink.hpp>

class QCheckBox;
class QTreeView;

namespace aide::gui
{
    class LogRecordModel;

    /**
     * @brief The content of the built-in Log Tool Window: the records of a
     * QtLogSink, those buffered when it is created and then new ones.
     */
    class LogView : public QWidget
    {
        Q_OBJECT
    public:
        explicit LogView(const QtLogSink& sink, QWidget* parent = nullptr);

    public slots:
        /// Shows @p record, unless it was shown before (same sequence).
        // The namespace is spelled out for the string-based connect.
        void append(const aide::LogRecord& record);

    private:
        std::optional<std::uint64_t> m_lastSequence;
        LogRecordModel* m_model{nullptr};
        QTreeView* m_view{nullptr};
        QCheckBox* m_autoScroll{nullptr};
    };
} // namespace aide::gui

#endif // AIDE_LOG_VIEW_HPP
