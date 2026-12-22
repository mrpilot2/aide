
#ifndef AIDE_AIDE_TABLE_VIEW_HPP
#define AIDE_AIDE_TABLE_VIEW_HPP

#include <QString>
#include <QTableView>

#include <aide/gui/widgets/aidewidgets_export.h>

class QPaintEvent;

namespace aide::widgets
{
    class AIDEWIDGETS_EXPORT AideTableView : public QTableView
    {
    public:
        explicit AideTableView(QWidget* parent);

        void setPlaceHolderText(QString text);

    protected:
        void paintEvent(QPaintEvent* event) override;

    private:
        QString placeHolderText;
    };
} // namespace aide::widgets

#endif // AIDE_AIDE_TABLE_VIEW_HPP
