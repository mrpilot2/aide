#include "logview.hpp"

#include <array>

#include <QAbstractSlider>
#include <QCheckBox>
#include <QComboBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QScrollBar>
#include <QSortFilterProxyModel>
#include <QTreeView>
#include <QVBoxLayout>

#include "logrecordmodel.hpp"

using aide::LogLevel;
using aide::QtLogSink;
using aide::gui::LogRecordModel;
using aide::gui::LogView;

namespace
{
    // Accepts the records at or above a minimum level.
    class LevelFilterModel : public QSortFilterProxyModel
    {
    public:
        using QSortFilterProxyModel::QSortFilterProxyModel;

        void setMinimumLevel(LogLevel level)
        {
#if QT_VERSION >= QT_VERSION_CHECK(6, 10, 0)
            beginFilterChange();
            m_minimumLevel = level;
            endFilterChange(QSortFilterProxyModel::Direction::Rows);
#else
            m_minimumLevel = level;
            invalidateRowsFilter();
#endif
        }

    protected:
        [[nodiscard]] bool filterAcceptsRow(
            int sourceRow, const QModelIndex& sourceParent) const override
        {
            const auto level = sourceModel()
                                   ->index(sourceRow, 0, sourceParent)
                                   .data(LogRecordModel::LevelRole)
                                   .toInt();
            return level >= static_cast<int>(m_minimumLevel);
        }

    private:
        LogLevel m_minimumLevel{LogLevel::Trace};
    };

    constexpr std::array FILTER_LEVELS{LogLevel::Trace, LogLevel::Debug,
                                       LogLevel::Info,  LogLevel::Warn,
                                       LogLevel::Error, LogLevel::Critical};
} // namespace

LogView::LogView(const QtLogSink& sink, QWidget* parent)
    : QWidget(parent)
    , m_model{new LogRecordModel(this)}
    , m_view{new QTreeView(this)}
    , m_autoScroll{new QCheckBox(tr("&Auto-scroll"), this)}
{
    auto* filter = new LevelFilterModel(this);
    filter->setSourceModel(m_model);

    auto* levelFilter = new QComboBox(this);
    levelFilter->setObjectName("aide_logLevelFilter");
    for (const auto level : FILTER_LEVELS) {
        levelFilter->addItem(LogRecordModel::levelName(level),
                             static_cast<int>(level));
    }
    connect(levelFilter, &QComboBox::currentIndexChanged, filter,
            [filter, levelFilter](int index) {
                filter->setMinimumLevel(static_cast<LogLevel>(
                    levelFilter->itemData(index).toInt()));
            });
    auto* levelLabel = new QLabel(tr("&Level:"), this);
    levelLabel->setBuddy(levelFilter);

    m_view->setObjectName("aide_logRecords");
    m_view->setRootIsDecorated(false);
    m_view->setUniformRowHeights(true);
    m_view->setModel(filter);

    m_autoScroll->setObjectName("aide_logAutoScroll");
    m_autoScroll->setChecked(true);
    m_autoScroll->setToolTip(tr("Scroll to each new record as it arrives"));
    connect(m_autoScroll, &QCheckBox::toggled, this, [this](bool checked) {
        if (checked) { m_view->scrollToBottom(); }
    });
    connect(filter, &QAbstractItemModel::rowsInserted, this, [this] {
        if (m_autoScroll->isChecked()) { m_view->scrollToBottom(); }
    });
    // actionTriggered is emitted for the user's scrolling only, before the
    // value changes: scrolling away from the end pauses auto-scroll, back
    // to the end resumes it.
    auto* scrollBar = m_view->verticalScrollBar();
    connect(scrollBar, &QAbstractSlider::actionTriggered, this,
            [this, scrollBar] {
                m_autoScroll->setChecked(scrollBar->sliderPosition() ==
                                         scrollBar->maximum());
            });

    auto* controls = new QHBoxLayout;
    controls->addWidget(levelLabel);
    controls->addWidget(levelFilter);
    controls->addWidget(m_autoScroll);
    controls->addStretch();

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins({});
    layout->addLayout(controls);
    layout->addWidget(m_view);

    // Connect before reading the buffer so no record falls in between;
    // append() drops the ones that arrive both ways.
    // String-based connect on purpose: QtLogSink lives in AideCore, and a
    // pointer-to-member connect references the sender's staticMetaObject
    // data symbol, which is not exported across DLL boundaries on MSVC
    // (CMAKE_WINDOWS_EXPORT_ALL_SYMBOLS exports functions, not data). The
    // string form resolves the signal at runtime via the exported virtual
    // metaObject(), so it links there.
    connect(&sink, SIGNAL(recordLogged(aide::LogRecord)), this,
            SLOT(append(aide::LogRecord)));
    for (const auto& record : sink.records()) {
        append(record);
    }
}

void LogView::append(const aide::LogRecord& record)
{
    if (m_lastSequence.has_value() && record.sequence <= *m_lastSequence) {
        return;
    }
    m_lastSequence = record.sequence;
    m_model->append(record);
}
